using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetPropertyValueSummary.
    public class GetPropertyValueSummaryComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetPropertyValueSummary";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "properties",
            new[]
            {
                SchemaParameter.Field(
                    "propertyId",
                    "PropertyGuids",
                    SchemaKind.Guid,
                    "The identifier of a property."),
                SchemaParameter.Value(
                    "elements",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The elements to read, for example the selection. Without them the elements of the current " +
                        "database, or of the given databases, are read as GetAllElements lists them, with the filters.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "filters",
                    "Filters",
                    SchemaKind.Text,
                    "Without elements: read only the elements that pass every filter, as GetAllElements lists them.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "databases",
                    "DatabaseGuids",
                    SchemaKind.Guid,
                    "Without elements: the databases to read, together. Default: the current database. An element in " +
                        "several of them is read once.",
                    optional: true,
                    list: true),
                SchemaParameter.Value(
                    "filter",
                    "Filter_JSON",
                    SchemaKind.Json,
                    "Read only the elements of these types, home stories and layers. It narrows the given elements " +
                        "too. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "propertyCriteria",
                    "PropertyCriteria_JSON",
                    SchemaKind.Json,
                    "Read only the elements that match all of these conditions on property values (as " +
                        "GetElementsByCriteria takes them). It narrows the given elements too. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "minCount",
                    "MinCount",
                    SchemaKind.Integer,
                    "List only the values that at least this many elements have: 2 lists only the repeated values, " +
                        "such as duplicate Element IDs. Default: 1.",
                    optional: true),
                SchemaParameter.Value(
                    "maxValues",
                    "MaxValues",
                    SchemaKind.Integer,
                    "List at most this many values per property, the most frequent first (valuesTruncated tells when " +
                        "there were more). Default: 50.",
                    optional: true),
                SchemaParameter.Value(
                    "samplesPerValue",
                    "SamplesPerValue",
                    SchemaKind.Integer,
                    "The number of elements named for each value and for the blanks, so that a few of them can be " +
                        "shown or selected. Default: 3.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "propertyId",
                    "PropertyGuids",
                    SchemaKind.Guid,
                    "The identifier of a property."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "elementCount",
                    "ElementCounts",
                    SchemaKind.Integer,
                    "The number of elements read."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "notAvailableCount",
                    "NotAvailableCounts",
                    SchemaKind.Integer,
                    "The number of elements the property is not available for (it does not apply to them, or " +
                        "Archicad could not evaluate it)."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "blank",
                    "Blank_JSON",
                    SchemaKind.Json,
                    "The elements whose value is empty. As JSON."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "distinctValueCount",
                    "DistinctValueCounts",
                    SchemaKind.Integer,
                    "The number of different non-empty values."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "values",
                    "Values_JSON",
                    SchemaKind.Json,
                    "The values, the most frequent first. As JSON."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "valuesTruncated",
                    "ValuesTruncated",
                    SchemaKind.Boolean,
                    "True when more values qualified than were listed."),
                SchemaParameter.ItemField(
                    "propertyValueSummaries",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded)."),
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

        public GetPropertyValueSummaryComponent()
            : base(
                "GetPropertyValueSummary",
                "Returns, per given property, the distinct values of the elements with the number of elements " +
                "that have each, the number with an empty value and the number for which the property is not " +
                "available, plus a few sample elements per value. It reads the given elements, or the elements " +
                "GetAllElements lists with the same filters, narrowed by type, story, layer and property value " +
                "like GetElementsByCriteria, so finding duplicate IDs (minCount 2), checking a naming scheme or " +
                "spotting missing values needs one small answer instead of every element's value.",
                GroupNames.ElementDetails)
        {
        }

        protected override void AddInputs() => Command.AddInputs(this);

        protected override void AddOutputs() => Command.AddOutputs(this);

        protected override void Solve(
            IGH_DataAccess da) =>
            Command.Solve(
                this,
                da,
                parameters =>
                {
                    SchemaCommand.WrapIds(parameters, "elements", "elementId");
                    SchemaCommand.WrapIds(parameters, "databases", "databaseId");
                    return TryGetCadResponse(CommandName, parameters, ToAddOn, out var response)
                        ? response
                        : null;
                });

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.GetPropertyValueSummary;

        public override Guid ComponentGuid =>
            new Guid("4a290a97-1550-4294-b8e4-f1a49858f266");
    }
}
