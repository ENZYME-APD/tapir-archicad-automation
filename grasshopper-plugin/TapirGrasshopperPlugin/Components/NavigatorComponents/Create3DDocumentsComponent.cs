using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of Create3DDocuments.
    public class Create3DDocumentsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "Create3DDocuments";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "documentsData",
            new[]
            {
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "The name of the new 3D Document."),
                SchemaParameter.Field(
                    "referenceId",
                    "ReferenceIds",
                    SchemaKind.Text,
                    "The reference ID of the new 3D Document.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "databases",
                    "databaseId",
                    "DatabaseGuids",
                    SchemaKind.Guid,
                    "The identifier of a database"),
                SchemaParameter.ItemField(
                    "databases",
                    "navigatorItemId",
                    "NavigatorItemGuids",
                    SchemaKind.Guid,
                    "The Project Map item of the new database, for ChangeWindow or CreateDrawings. Missing when the " +
                        "item could not be found."),
                SchemaParameter.ItemField(
                    "databases",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public Create3DDocumentsComponent()
            : base(
                "Create3DDocuments",
                "Creates 3D Documents with the given names and reference IDs, in the Project Map's 3D Documents " +
                "folder. Archicad gives each its starting settings; Get3DDocumentSettings reads them and " +
                "Set3DDocumentSettings changes its view, cut and filter. Returns the databaseId and the Project " +
                "Map navigatorItemId of each new 3D Document.",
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
            Properties.Resources.Create3DDocuments;

        public override Guid ComponentGuid =>
            new Guid("d4426a7a-a20b-4909-900e-50af0771a5bd");
    }
}
