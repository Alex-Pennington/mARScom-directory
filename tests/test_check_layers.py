# SPDX-License-Identifier: GPL-3.0-or-later
"""The layer check accepts this checkout and refuses each kind of outward reach."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import check_layers  # noqa: E402

POLICY = json.loads((ROOT / "layers.json").read_text())


def found(files):
    with tempfile.TemporaryDirectory() as tmp:
        for name, text in files.items():
            path = Path(tmp, name)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        return list(check_layers.violations(Path(tmp), POLICY))


class CheckLayers(unittest.TestCase):
    def test_this_checkout_is_clean(self):
        self.assertEqual(list(check_layers.violations(ROOT, POLICY)), [])

    def test_accepts_a_leaf(self):
        self.assertEqual(found({
            "src/directory.h": "#include <string>\n#include <cstdint>\n",
            "src/directory.cpp": '#include "directory.h"\n#include <vector>\n',
            "tools/export.py": "import json\nimport hashlib\nimport lookup\n",
            "tools/lookup.py": "import re\n",
            "CMakeLists.txt": "project(directory)\n",
        }), [])

    def test_refuses_a_sibling_by_include(self):
        self.assertEqual(found({"src/a.cpp": '#include "ale3g_encode.h"\n'}),
                         ["src/a.cpp: includes ale3g_encode.h (outside this repository)"])
        self.assertEqual(found({"src/a.cpp": "#include <modem/m110a.h>\n"}),
                         ["src/a.cpp: includes modem/m110a.h (outside this repository)"])

    def test_refuses_a_sibling_by_import(self):
        self.assertEqual(found({"tools/a.py": "import ale_rlsu\n"}),
                         ["tools/a.py: imports ale_rlsu (outside this repository)"])
        self.assertEqual(found({"tools/a.py": "import requests\n"}),
                         ["tools/a.py: imports requests (outside this repository)"])

    def test_refuses_a_sibling_by_name_in_the_build(self):
        self.assertEqual(found({"CMakeLists.txt": "set(LINK ../mARScom-link)\n"}),
                         ["CMakeLists.txt: names mARScom-link"])
        self.assertEqual(found({"tools/a.py": '"""See marscom-station."""\n'}),
                         ["tools/a.py: names mARScom-station"])

    def test_refuses_radio_socket_process_and_database(self):
        self.assertEqual(found({"tools/a.py": "import socket\nimport sqlite3\nimport subprocess\n"}), [
            "tools/a.py: imports socket (forbidden in this layer)",
            "tools/a.py: imports sqlite3 (forbidden in this layer)",
            "tools/a.py: imports subprocess (forbidden in this layer)"])
        self.assertEqual(found({"src/a.cpp": "#include <sys/socket.h>\n#include <sqlite3.h>\n#include <termios.h>\n"}), [
            "src/a.cpp: includes sys/socket.h (forbidden in this layer)",
            "src/a.cpp: includes sqlite3.h (forbidden in this layer)",
            "src/a.cpp: includes termios.h (forbidden in this layer)"])


    def test_refuses_signature_and_compression_code(self):
        # Apps checks the signature and network unpacks the transfer (LAYERS.md).
        self.assertEqual(found({"tools/a.py": "from cryptography.hazmat import primitives\nimport zlib\n"}), [
            "tools/a.py: imports cryptography.hazmat (forbidden in this layer)",
            "tools/a.py: imports zlib (forbidden in this layer)"])
        self.assertEqual(found({"src/a.cpp": "#include <openssl/evp.h>\n#include <zlib.h>\n"}), [
            "src/a.cpp: includes openssl/evp.h (forbidden in this layer)",
            "src/a.cpp: includes zlib.h (forbidden in this layer)"])


if __name__ == "__main__":
    unittest.main()
