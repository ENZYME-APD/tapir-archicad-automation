using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of ChangeLayoutSubsetSettings.
    public class ChangeLayoutSubsetSettingsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ChangeLayoutSubsetSettings";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "subsets",
            new[]
            {
                SchemaParameter.Field(
                    "navigatorItemId",
                    "NavigatorItemGuids",
                    SchemaKind.Guid,
                    "The subset to change, from GetNavigatorItemTree or CreateLayoutSubset."),
                SchemaParameter.Field(
                    "settings",
                    "Settings_JSON",
                    SchemaKind.Json,
                    "The settings to change, as JSON with the field names of CreateLayoutSubset, e.g. " +
                        "{\"name\": \"Sections\", \"ownPrefix\": \"S\", \"numberingStyle\": \"1\", \"startAt\": 1}. " +
                        "Also: customNumber, continueNumbering, useUpperPrefix, includeToIDSequence, " +
                        "customNumbering, addOwnPrefix. The ones not given keep the value the subset has.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "subsets",
                    "navigatorItemId",
                    "NavigatorItemGuids",
                    SchemaKind.Guid,
                    "The new subset, with the new settings, holding the layouts and subsets of the old one in their " +
                        "order, right after the old one in the Layout Book."),
                SchemaParameter.ItemField(
                    "subsets",
                    "oldNavigatorItemId",
                    "OldNavigatorItemGuids",
                    SchemaKind.Guid,
                    "The old subset, now empty. The Archicad API cannot delete a subset: delete it in Archicad."),
                SchemaParameter.ItemField(
                    "subsets",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public ChangeLayoutSubsetSettingsComponent()
            : base(
                "ChangeLayoutSubsetSettings",
                "Changes the settings of existing Layout Book subsets (name, ID prefix, numbering style, start " +
                "at, ...), the fields of CreateLayoutSubset; the ones not given keep their value. The Archicad " +
                "API can neither change the settings of a subset nor delete one, so a new subset is created with " +
                "the changed settings right after the old one, and the old one's layouts and subsets are moved " +
                "into it in their order; when a move fails, the ones moved before are moved back. The old subset " +
                "is left empty, and its id is returned with the new one's: delete it in Archicad. These " +
                "navigator functions are not undoable.",
                GroupNames.Navigator)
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
            Properties.Resources.ChangeLayoutSubsetSettings;

        public override Guid ComponentGuid =>
            new Guid("2e41b7b8-ce79-4214-a4c7-2ecf614b65b5");
    }
}
