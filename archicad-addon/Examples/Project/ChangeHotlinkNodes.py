"""Relinks the first hotlink node to a copy of its source file in the temp folder with ChangeHotlinkNodes, then back.

Needs at least one hotlink whose source is a file on disk. Archicad may give a relinked node a new id,
so each step goes on with the hotlinkNodeId the previous one returned.
"""
import os
import shutil
import tempfile
import aclib

hotlinks = aclib.RunTapirCommand ('GetHotlinks')['hotlinks']
if not hotlinks:
    raise SystemExit ('No hotlink in the project.')
node = hotlinks[0]

copyPath = os.path.join (tempfile.mkdtemp (), os.path.basename (node['location']))
shutil.copyfile (node['location'], copyPath)

def Relink (nodeId, path):
    changed = aclib.RunTapirCommand ('ChangeHotlinkNodes', {
        'hotlinkNodes': [{'hotlinkNodeId': nodeId, 'sourceLocation': path}]
    })
    aclib.PrintJson (changed)
    updated = aclib.RunTapirCommand ('UpdateHotlinks', {
        'hotlinkNodes': [{'hotlinkNodeId': changed['executionResults'][0]['hotlinkNodeId']}]
    })
    return updated['executionResults'][0]['hotlinkNodeId']

nodeId = Relink (node['hotlinkNodeId'], copyPath)
aclib.RunTapirCommand ('GetHotlinks')
Relink (nodeId, node['location'])
