# Tapir demo files

Large files that used to live in `sandbox/grasshopper-plugin/Examples/` on `main`. They are kept on
this branch, which shares no history with `main`, so a checkout of `main` (every CI job, bot run and
tester) no longer downloads them (#3174). Download one from its page on GitHub ("Download raw file").

| File | Size | What it is |
|---|---|---|
| `Skewed_presentation/PLN/tAPIr_demo.pln` | 9.7 MB | The Archicad demo project of the Grasshopper presentation (#181) |
| `Skewed_presentation/PLN/tAPIr_demo.bpn` | 9.4 MB | Archicad's backup of that project |
| `Skewed_presentation/BIMx/tAPIr_demo.bimx` | 6.2 MB | The BIMx hypermodel of the demo project |
| `Skewed_presentation/BIMx/lilnks_to_layouts.csv` | 0.4 kB | Links to the hypermodel's layouts |
| `Skewed_presentation/BIMx/tapir_extension.bimxx` | 1.5 kB | BIMx extension that opens the Window Spec layout of the hypermodel |
| `Skewed_presentation/GH/*.gh` | 55 kB | The presentation's Grasshopper definitions (also on `main`) |
| `tapir_selection methods.zip` | 9.2 MB | Grasshopper selection methods examples |

Archicad's lock file of the project (`tAPIr_demo.pln.lck`) is left out. Every file is also in the
history of `main`, at commit `e4c19e75`.

Keep this branch: it is in the `KEEP` list of `.github/workflows/delete_merged_branches.yml`.
Add a file here by committing to this branch, never to `main`.
