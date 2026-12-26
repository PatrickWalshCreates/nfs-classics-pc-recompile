# SPDX-License-Identifier: GPL-3.0-or-later
"""run.py <script.py> [arguments]: runs a script of the kit with its own folder on the module path. Python's embeddable
package leaves that folder out."""
import os
import runpy
import sys

sys.dont_write_bytecode = True
sys.argv = sys.argv[1:]
sys.path.insert(0, os.path.dirname(os.path.abspath(sys.argv[0])))
runpy.run_path(sys.argv[0], run_name="__main__")
