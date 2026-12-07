using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.AttributesComponents
{
    // Written by tools/new_gh_component.py from the schemas of DuplicateAttributes.
    public class DuplicateAttributesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "DuplicateAttributes";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "attributes",
            new[]
            {
                SchemaParameter.Field(
                    "attributeId",
                    "AttributeGuids",
                    SchemaKind.Guid,
                    "The attribute to duplicate. Either attributeId, or attributeType together with attributeIndex, " +
                        "must be given.",
                    optional: true),
                SchemaParameter.Field(
                    "attributeType",
                    "AttributeTypes",
                    SchemaKind.Text,
                    "The type of the attribute to duplicate, used with attributeIndex when attributeId is not given. " +
                        "One of: Layer, Line, Fill, Composite, Surface, LayerCombination, ZoneCategory, Profile, " +
                        "PenTable, MEPSystem, OperationProfile, BuildingMaterial.",
                    optional: true),
                SchemaParameter.Field(
                    "attributeIndex",
                    "AttributeIndexes",
                    SchemaKind.Integer,
                    "The index of the attribute to duplicate, used with attributeType when attributeId is not given.",
                    optional: true),
                SchemaParameter.Field(
                    "newName",
                    "NewNames",
                    SchemaKind.Text,
                    "The name of the copy. It must not be empty or the name of another attribute of the same type.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "attributeIds",
                    "attributeId",
                    "AttributeGuids",
                    SchemaKind.Guid,
                    "The identifier of the copy."),
                SchemaParameter.ItemField(
                    "attributeIds",
                    "warnings",
                    "Warnings_JSON",
                    SchemaKind.Json,
                    "What of the source could not be copied: a classification item, a property value or the " +
                        "attribute folder. Only present when something could not be copied; the copy itself exists. As " +
                        "JSON."),
                SchemaParameter.ItemField(
                    "attributeIds",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public DuplicateAttributesComponent()
            : base(
                "DuplicateAttributes",
                "Duplicates attributes of any type that can be created (layers, line types, fills, composites, " +
                "surfaces, layer combinations, zone categories, profiles, pen tables, MEP systems, operation " +
                "profiles, building materials), each given by attributeId or by attributeType and " +
                "attributeIndex, under a new name. The copy gets every setting of the source with its extended " +
                "definition (composite skins, profile geometry, fill pattern, layer combination and pen table " +
                "items), its classification items, the values of its custom properties that are not the default, " +
                "and from Archicad 26 its attribute folder. A new name that is empty or already used by an " +
                "attribute of the same type is an error item, never a rename; pens and fonts cannot be created, " +
                "so they are error items too. Archicad chooses the index of the copy (ReindexAttributes can move " +
                "it) and gives it a new attribute id. What could not be copied (a classification item, a " +
                "property value, the folder) is listed in the warnings of the copy. Returns one item per input " +
                "attribute.",
                GroupNames.Attributes)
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
            Properties.Resources.DuplicateAttributes;

        public override Guid ComponentGuid =>
            new Guid("76861a37-265d-431d-a7a7-22cd2d750532");
    }
}
