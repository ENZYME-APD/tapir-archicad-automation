"""Tests of the pack of the built-in scripts the add-on carries: archicad-addon/Tools/PackBuiltInScripts.py, which
packs builtin-scripts/ while the resources are compiled, and archicad-addon/Sources/BuiltInScriptsBundle.cpp, which
the palette reads it with before it writes the scripts out.

BuiltInScriptsBundle.cpp is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the
machine (skipped when there is none) and drive it through a small program.

    python -m unittest discover tools/tests
"""

import hashlib
import importlib.util
import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
SOURCES = ROOT / 'archicad-addon' / 'Sources'
BUILT_IN_SCRIPTS = ROOT / 'builtin-scripts'

_spec = importlib.util.spec_from_file_location ('PackBuiltInScripts', ROOT / 'archicad-addon' / 'Tools' / 'PackBuiltInScripts.py')
PackBuiltInScripts = importlib.util.module_from_spec (_spec)
_spec.loader.exec_module (PackBuiltInScripts)

# Reads the pack given as its first argument. Prints "invalid", or the id, then one line per file
# "<size> <sha-256 of the content> <path>"; with "id" as second argument, only the id read from the first line.
DRIVER = r'''
#include "BuiltInScriptsBundle.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

// A tiny SHA-256, so that the test compares contents without writing them out.
static const unsigned int K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,
    0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,
    0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
    0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,
    0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
    0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static unsigned int R (unsigned int x, int n) { return (x >> n) | (x << (32 - n)); }
static std::string Sha256 (const std::vector<char>& data)
{
    unsigned int h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::vector<unsigned char> m (data.begin (), data.end ());
    const unsigned long long bits = static_cast<unsigned long long> (data.size ()) * 8;
    m.push_back (0x80);
    while (m.size () % 64 != 56) m.push_back (0);
    for (int i = 7; i >= 0; --i) m.push_back (static_cast<unsigned char> (bits >> (i * 8)));
    for (size_t c = 0; c < m.size (); c += 64) {
        unsigned int w[64];
        for (int i = 0; i < 16; ++i) w[i] = (m[c+4*i] << 24) | (m[c+4*i+1] << 16) | (m[c+4*i+2] << 8) | m[c+4*i+3];
        for (int i = 16; i < 64; ++i) w[i] = w[i-16] + (R (w[i-15], 7) ^ R (w[i-15], 18) ^ (w[i-15] >> 3)) + w[i-7] + (R (w[i-2], 17) ^ R (w[i-2], 19) ^ (w[i-2] >> 10));
        unsigned int a=h[0],b=h[1],cc=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            const unsigned int t1 = hh + (R (e, 6) ^ R (e, 11) ^ R (e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
            const unsigned int t2 = (R (a, 2) ^ R (a, 13) ^ R (a, 22)) + ((a & b) ^ (a & cc) ^ (b & cc));
            hh = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=cc;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (unsigned int v : h) for (int i = 28; i >= 0; i -= 4) out += hex[(v >> i) & 15];
    return out;
}

int main (int argc, char** argv)
{
    std::ifstream in (argv[1], std::ios::binary);
    const std::vector<char> data ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
    if (argc > 2 && std::string (argv[2]) == "id") {
        std::string id;
        std::cout << (ReadBuiltInScriptsBundleId (data.data (), data.size (), id) ? id : std::string ("invalid")) << "\n";
        return 0;
    }
    BuiltInScriptsBundle bundle;
    if (!ReadBuiltInScriptsBundle (data.data (), data.size (), bundle)) {
        std::cout << "invalid\n";
        return 0;
    }
    std::cout << bundle.id << "\n";
    for (const BundledFile& file : bundle.files) {
        std::cout << file.content.size () << " " << Sha256 (file.content) << " " << file.path << "\n";
    }
    return 0;
}
'''


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


class PackTest (unittest.TestCase):

    def test_packs_every_file_of_the_folder_but_caches (self):
        with tempfile.TemporaryDirectory () as folder:
            root = pathlib.Path (folder)
            (root / 'utilities').mkdir ()
            (root / '__pycache__').mkdir ()
            (root / 'A.py').write_bytes (b'print (1)\n')
            (root / 'utilities' / '__init__.py').write_bytes (b'')
            (root / '__pycache__' / 'A.cpython-312.pyc').write_bytes (b'\0')
            (root / 'B.pyc').write_bytes (b'\0')
            (root / '.DS_Store').write_bytes (b'\0')
            paths = [path for path, _ in PackBuiltInScripts.CollectFiles (root)]
            self.assertEqual (paths, ['builtin-scripts/A.py', 'builtin-scripts/utilities/__init__.py'])

    def test_the_id_is_the_hash_of_the_files (self):
        packed = PackBuiltInScripts.Pack (BUILT_IN_SCRIPTS)
        firstLine, body = packed.split (b'\n', 1)
        self.assertTrue (firstLine.startswith (PackBuiltInScripts.FORMAT_LINE))
        self.assertEqual (firstLine[len (PackBuiltInScripts.FORMAT_LINE):].decode (), hashlib.sha256 (body).hexdigest ())
        self.assertEqual (packed, PackBuiltInScripts.Pack (BUILT_IN_SCRIPTS), 'the same files give the same pack')

    def test_write_pack_keeps_an_unchanged_file (self):
        with tempfile.TemporaryDirectory () as folder:
            output = pathlib.Path (folder) / 'out' / 'BuiltInScripts.pack'
            PackBuiltInScripts.WritePack (BUILT_IN_SCRIPTS, output)
            stamp = output.stat ().st_mtime_ns
            PackBuiltInScripts.WritePack (BUILT_IN_SCRIPTS, output)
            self.assertEqual (output.stat ().st_mtime_ns, stamp)


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class ReadPackTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'pack'
        subprocess.run ([FindCompiler (), '-std=c++17', '-O1', '-I', str (SOURCES), str (driver),
            str (SOURCES / 'BuiltInScriptsBundle.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Read (self, packed: bytes, *arguments):
        packFile = pathlib.Path (self.tempDir.name) / 'test.pack'
        packFile.write_bytes (packed)
        return subprocess.run ([str (self.binary), str (packFile), *arguments], check = True,
            capture_output = True, text = True).stdout.splitlines ()

    def test_reads_back_every_built_in_script (self):
        packed = PackBuiltInScripts.Pack (BUILT_IN_SCRIPTS)
        lines = self.Read (packed)
        expected = [hashlib.sha256 (packed.split (b'\n', 1)[1]).hexdigest ()]
        for path, content in PackBuiltInScripts.CollectFiles (BUILT_IN_SCRIPTS):
            expected.append (f'{len (content)} {hashlib.sha256 (content).hexdigest ()} {path}')
        self.assertEqual (lines, expected)
        self.assertTrue (any (line.endswith (' builtin-scripts/utilities/__init__.py') for line in lines), 'an empty file is packed too')
        self.assertEqual (self.Read (packed, 'id'), expected[:1])

    def test_an_empty_folder_is_a_pack_without_files (self):
        with tempfile.TemporaryDirectory () as folder:
            packed = PackBuiltInScripts.Pack (pathlib.Path (folder))
        self.assertEqual (self.Read (packed), [hashlib.sha256 (b'').hexdigest ()])

    def Entry (self, path: bytes, content: bytes) -> bytes:
        return b'file ' + str (len (content)).encode () + b' ' + path + b'\n' + content + b'\n'

    def Packed (self, body: bytes) -> bytes:
        return PackBuiltInScripts.FORMAT_LINE + hashlib.sha256 (body).hexdigest ().encode () + b'\n' + body

    def test_content_may_hold_any_byte (self):
        content = bytes (range (256)) + b'\nfile 3 x\n'
        lines = self.Read (self.Packed (self.Entry (b'builtin-scripts/data.bin', content)))
        self.assertEqual (lines[1], f'{len (content)} {hashlib.sha256 (content).hexdigest ()} builtin-scripts/data.bin')

    def test_refuses_what_is_no_pack (self):
        good = self.Entry (b'builtin-scripts/A.py', b'x')
        cases = {
            'no first line': b'',
            'another format': b'tapir-built-in-scripts 2 ' + b'0' * 64 + b'\n',
            'a short id': PackBuiltInScripts.FORMAT_LINE + b'abc\n',
            'an upper-case id': PackBuiltInScripts.FORMAT_LINE + b'A' * 64 + b'\n',
            'an entry cut short': self.Packed (good[:-3]),
            'no line break after the content': self.Packed (good[:-1] + b'x'),
            'a size larger than the rest': self.Packed (b'file 99 builtin-scripts/A.py\nx\n'),
            'no size': self.Packed (b'file  builtin-scripts/A.py\nx\n'),
            'something else than an entry': self.Packed (b'folder builtin-scripts\n'),
            'a path twice': self.Packed (good + good),
            'a parent folder': self.Packed (self.Entry (b'builtin-scripts/../../evil.py', b'x')),
            'an absolute path': self.Packed (self.Entry (b'/etc/evil.py', b'x')),
            'a drive': self.Packed (self.Entry (b'C:/evil.py', b'x')),
            'a backslash': self.Packed (self.Entry (b'builtin-scripts\\evil.py', b'x')),
            'an empty name': self.Packed (self.Entry (b'builtin-scripts//A.py', b'x')),
            'a trailing slash': self.Packed (self.Entry (b'builtin-scripts/', b'x')),
            'a dot': self.Packed (self.Entry (b'./A.py', b'x')),
        }
        for name, packed in cases.items ():
            with self.subTest (name):
                self.assertEqual (self.Read (packed), ['invalid'])

    def test_the_id_alone_is_read_from_the_first_line (self):
        packed = self.Packed (b'anything after the first line')
        self.assertEqual (self.Read (packed, 'id'), [packed.split (b'\n', 1)[0][len (PackBuiltInScripts.FORMAT_LINE):].decode ()])
        self.assertEqual (self.Read (b'nothing', 'id'), ['invalid'])


if __name__ == '__main__':
    unittest.main ()
