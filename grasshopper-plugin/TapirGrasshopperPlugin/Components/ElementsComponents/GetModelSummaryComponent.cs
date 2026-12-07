using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetModelSummary.
    public class GetModelSummaryComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetModelSummary";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "databases",
            new[]
            {
                SchemaParameter.Value(
                    "filters",
                    "Filters",
                    SchemaKind.Text,
                    "Count only the elements that pass every filter, as GetAllElements lists them. Objects that " +
                        "belong to another element (zone stamps, the parts of stairs and railings) are left out unless " +
                        "IncludeSubElemObjects is given.",
                    optional: true,
                    list: true),
                SchemaParameter.Field(
                    "databaseId",
                    "DatabaseGuids",
                    SchemaKind.Guid,
                    "The databases to count, together. Default (left empty): the current database. An element in " +
                        "several of them is counted once.",
                    optional: true),
                SchemaParameter.Value(
                    "filter",
                    "Filter_JSON",
                    SchemaKind.Json,
                    "Count only the elements of these types, home stories and layers. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "propertyCriteria",
                    "PropertyCriteria_JSON",
                    SchemaKind.Json,
                    "Count only the elements that match all of these conditions on property values (as " +
                        "GetElementsByCriteria takes them). As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "includeClassifications",
                    "IncludeClassifications",
                    SchemaKind.Boolean,
                    "Also count the elements per classification item (byClassification) and those with none " +
                        "(unclassifiedCount). Reads each element's classifications, so it takes longer on a large model. " +
                        "Default: false.",
                    optional: true),
                SchemaParameter.Value(
                    "groupByProperties",
                    "GroupByProperties_JSON",
                    SchemaKind.Json,
                    "Also count the elements per value of these properties, at most 10 (byProperty): the 50 most " +
                        "frequent values of each, the empty values and the elements the property is not available for. " +
                        "Reads each element's values, so it takes longer on a large model. GetPropertyValueSummary gives " +
                        "more values and sample elements. As JSON.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "elementCount",
                    "ElementCount",
                    SchemaKind.Integer,
                    "The number of elements counted."),
                SchemaParameter.ItemField(
                    "byType",
                    "elementType",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The element type, as GetElementsByType takes it."),
                SchemaParameter.ItemField(
                    "byType",
                    "count",
                    "TypeCounts",
                    SchemaKind.Integer,
                    "The number of elements of each type."),
                SchemaParameter.ItemField(
                    "byStory",
                    "floorIndex",
                    "FloorIndexes",
                    SchemaKind.Integer,
                    "The floor index of the elements' home story."),
                SchemaParameter.ItemField(
                    "byStory",
                    "storyName",
                    "StoryNames",
                    SchemaKind.Text,
                    "The story's name; absent when no story has this index (elements of a layout or worksheet)."),
                SchemaParameter.ItemField(
                    "byStory",
                    "count",
                    "StoryCounts",
                    SchemaKind.Integer,
                    "The number of elements on each home story."),
                SchemaParameter.ItemField(
                    "byLayer",
                    "attributeId",
                    "LayerGuids",
                    SchemaKind.Guid,
                    "The attribute identifier of each layer."),
                SchemaParameter.ItemField(
                    "byLayer",
                    "name",
                    "LayerNames",
                    SchemaKind.Text,
                    "The layer's name."),
                SchemaParameter.ItemField(
                    "byLayer",
                    "count",
                    "LayerCounts",
                    SchemaKind.Integer,
                    "The number of elements on each layer."),
                SchemaParameter.ItemField(
                    "byRenovationStatus",
                    "renovationStatus",
                    "RenovationStatus",
                    SchemaKind.Text,
                    "One of: Undefined, Existing, New, Demolished."),
                SchemaParameter.ItemField(
                    "byRenovationStatus",
                    "count",
                    "RenovationStatusCounts",
                    SchemaKind.Integer,
                    "The number of elements of each renovation status."),
                SchemaParameter.ItemField(
                    "byClassification",
                    "classificationId",
                    "ClassificationIds_JSON",
                    SchemaKind.Json,
                    "Only with IncludeClassifications: the classification system and item of each count. As JSON."),
                SchemaParameter.ItemField(
                    "byClassification",
                    "count",
                    "ClassificationCounts",
                    SchemaKind.Integer,
                    "Only with IncludeClassifications: the number of elements classified as each item."),
                SchemaParameter.Value(
                    "unclassifiedCount",
                    "UnclassifiedCount",
                    SchemaKind.Integer,
                    "Only with includeClassifications: the number of elements classified in no system."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "propertyId",
                    "PropertyGuids",
                    SchemaKind.Guid,
                    "The identifier of a property."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "elementCount",
                    "ElementCounts",
                    SchemaKind.Integer,
                    "The number of elements read."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "notAvailableCount",
                    "NotAvailableCounts",
                    SchemaKind.Integer,
                    "The number of elements the property is not available for (it does not apply to them, or " +
                        "Archicad could not evaluate it)."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "blank",
                    "Blank_JSON",
                    SchemaKind.Json,
                    "The elements whose value is empty. As JSON."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "distinctValueCount",
                    "DistinctValueCounts",
                    SchemaKind.Integer,
                    "The number of different non-empty values."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "values",
                    "Values_JSON",
                    SchemaKind.Json,
                    "The values, the most frequent first. As JSON."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "valuesTruncated",
                    "ValuesTruncated",
                    SchemaKind.Boolean,
                    "True when more values qualified than were listed."),
                SchemaParameter.ItemField(
                    "byProperty",
                    "error",
                    "PropertyErrorMessages",
                    SchemaKind.Error,
                    "Error message of each property summary (empty when it succeeded)."),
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

        public GetModelSummaryComponent()
            : base(
                "GetModelSummary",
                "Returns in one small answer what the current database (or the given databases) holds: the " +
                "number of elements per type, per home story, per layer and per renovation status, with " +
                "includeClassifications per classification item, and with groupByProperties per value of the " +
                "given properties. It counts the elements GetAllElements lists, with the same filters (and, like " +
                "GetElementsByCriteria, by type, story, layer and property value), so a script, a dashboard or " +
                "an AI assistant learns the make-up of the model without listing every element.",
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
                parameters => TryGetCadResponse(CommandName, parameters, ToAddOn, out var response)
                    ? response
                    : null);

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.GetModelSummary;

        public override Guid ComponentGuid =>
            new Guid("b93d7988-da7a-4172-a0c8-2e92a2e11a25");
    }
}
