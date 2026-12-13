using Grasshopper;
using Grasshopper.Kernel;
using Grasshopper.Kernel.Data;
using Newtonsoft.Json.Linq;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetElementTable.
    public class GetElementTableComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetElementTable";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "columns",
                    "Columns",
                    SchemaKind.Text,
                    "The columns of the table after the element's guid, in this order, at most 50. Each is a field of " +
                        "every element (one of: ElementID, ElementType, Layer, Story, RenovationStatus) or the Guid of a " +
                        "property (GetPropertyIds finds it), whose value is given as Archicad displays it.",
                    list: true),
                SchemaParameter.Value(
                    "elements",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The elements to list, for example the selection, in this order. Without them the elements of the " +
                        "current database, or of the given databases, are listed as GetAllElements lists them, with the " +
                        "filters.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "filters",
                    "Filters",
                    SchemaKind.Text,
                    "Without elements: list only the elements that pass every filter, as GetAllElements lists them.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "databases",
                    "DatabaseGuids",
                    SchemaKind.Guid,
                    "Without elements: the databases to list, together. Default: the current database. An element in " +
                        "several of them is listed once.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "filter",
                    "Filter_JSON",
                    SchemaKind.Json,
                    "List only the elements of these types, home stories and layers. It narrows the given elements " +
                        "too. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "propertyCriteria",
                    "PropertyCriteria_JSON",
                    SchemaKind.Json,
                    "List only the elements that match all of these conditions on property values (as " +
                        "GetElementsByCriteria takes them). It narrows the given elements too. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "offset",
                    "Offset",
                    SchemaKind.Integer,
                    "Skip this many rows: the NextOffset of the previous page. Default: 0.",
                    optional: true),
                SchemaParameter.Value(
                    "limit",
                    "Limit",
                    SchemaKind.Integer,
                    "Return at most this many rows. Default: 500.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "columns",
                    "Header",
                    SchemaKind.Text,
                    "The header of the table: guid, then the field name or the property's name of each given column.",
                    list: true),
                SchemaParameter.Value(
                    "totalRowCount",
                    "TotalRowCount",
                    SchemaKind.Integer,
                    "The number of listed elements, on every page."),
                SchemaParameter.Value(
                    "nextOffset",
                    "NextOffset",
                    SchemaKind.Integer,
                    "Only when more rows follow: the offset of the next page."),
                SchemaParameter.ItemField(
                    "executionResultForDatabases",
                    "success",
                    "DatabaseSuccess",
                    SchemaKind.Boolean,
                    "Only with DatabaseGuids: whether each database could be read."),
                SchemaParameter.ItemField(
                    "executionResultForDatabases",
                    "error",
                    "DatabaseErrors_JSON",
                    SchemaKind.Json,
                    "Only with DatabaseGuids: the error of each database that could not be read. As JSON.")
            });

        // The Rows output follows the outputs of Command.
        private const int RowsOutput = 5;

        public GetElementTableComponent()
            : base(
                "GetElementTable",
                "Returns chosen columns of elements as a compact table: a header, then one row of strings per " +
                "element (its guid, then each column: Element ID, type, layer, story, renovation status or any " +
                "property). It reads the given elements, or the elements GetAllElements lists with the same " +
                "filters, narrowed by type, story, layer and property value like GetElementsByCriteria, a page " +
                "at a time (offset, limit, nextOffset), so a schedule, an export or an AI assistant gets many " +
                "elements' data without the per-element objects of GetPropertyValuesOfElements.",
                GroupNames.ElementDetails)
        {
        }

        protected override void AddInputs() => Command.AddInputs(this);

        protected override void AddOutputs()
        {
            Command.AddOutputs(this);

            OutTextTree(
                "Rows",
                "One branch per element of this page: its guid, then the value of each column as text, in the " +
                "order of Header. A value is empty when the element has none or the property is not available " +
                "for it.");
        }

        protected override void Solve(
            IGH_DataAccess da)
        {
            JObject result = null;
            Command.Solve(
                this,
                da,
                parameters =>
                {
                    parameters["columns"] = ToColumns(parameters["columns"] as JArray);
                    SchemaCommand.WrapIds(parameters, "elements", "elementId");
                    SchemaCommand.WrapIds(parameters, "databases", "databaseId");
                    result = TryGetCadResponse(CommandName, parameters, ToAddOn, out var response)
                        ? response
                        : null;
                    return result;
                });

            if (result == null)
            {
                return;
            }

            var rows = new DataTree<object>();
            if (result["rows"] is JArray rowArray)
            {
                for (var i = 0; i < rowArray.Count; i++)
                {
                    var path = new GH_Path(i);
                    rows.EnsurePath(path);
                    if (rowArray[i] is JArray cells)
                    {
                        foreach (var cell in cells)
                        {
                            rows.Add(cell.Type == JTokenType.Null ? "" : cell.ToString(), path);
                        }
                    }
                }
            }
            da.SetDataTree(RowsOutput, rows);
        }

        // A column is a property when its text is a Guid, else a field name.
        private static JArray ToColumns(
            JArray texts)
        {
            var columns = new JArray();
            if (texts == null)
            {
                return columns;
            }

            foreach (var text in texts)
            {
                var value = text.ToString().Trim();
                columns.Add(
                    Guid.TryParse(value, out var guid)
                        ? new JObject { ["propertyId"] = new JObject { ["guid"] = guid.ToString() } }
                        : new JObject { ["field"] = value });
            }
            return columns;
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.GetElementTable;

        public override Guid ComponentGuid =>
            new Guid("e3e339fa-be46-4cab-aea2-b4a49e170fc1");
    }
}
