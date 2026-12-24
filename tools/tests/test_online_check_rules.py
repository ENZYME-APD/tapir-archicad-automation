"""Tests of archicad-addon/Sources/OnlineCheckRules.cpp: when Tapir goes online by itself (the onlineChecks setting
of Documents/Tapir/config.json), and how the Tapir menu writes that setting into config.json without touching the
rest of the file.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none) and drive it through a small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import json
import pathlib
import shutil
import subprocess
import tempfile
import unittest

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

# Commands: "due <setting> <last> <now>" prints 1 or 0; "name <setting>" prints the name it reads as;
# "set <key> <value>" followed by the JSON text up to a line "end" prints the new text (or "invalid") and "---".
DRIVER = r'''
#include "OnlineCheckRules.hpp"
#include <iostream>
#include <sstream>
#include <string>

int main ()
{
    std::string line;
    while (std::getline (std::cin, line)) {
        std::istringstream words (line);
        std::string command;
        words >> command;
        if (command == "due") {
            std::string setting;
            double last = 0, now = 0;
            words >> setting >> last >> now;
            std::cout << (IsAutomaticOnlineCheckDue (ReadOnlineChecksSetting (setting == "-" ? "" : setting), last, now) ? "1" : "0") << "\n";
        } else if (command == "name") {
            std::string setting;
            words >> setting;
            std::cout << OnlineChecksSettingName (ReadOnlineChecksSetting (setting == "-" ? "" : setting)) << "\n";
        } else if (command == "channel") {
            std::string channel;
            words >> channel;
            std::cout << UpdateChannelName (IsBetaUpdateChannel (channel == "-" ? "" : channel)) << "\n";
        } else if (command == "set") {
            std::string key, value;
            words >> key >> value;
            std::string text;
            bool first = true;
            while (std::getline (std::cin, line) && line != "end") {
                text += (first ? "" : "\n") + line;
                first = false;
            }
            std::string result = "unchanged";
            std::cout << (SetTopLevelJsonString (text, key, value, result) ? result : std::string ("invalid")) << "\n---\n";
        }
    }
    return 0;
}
'''

HOUR = 3600.0
NOW = 1_800_000_000.0


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class OnlineCheckRulesTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'rules'
        subprocess.run ([FindCompiler (), '-std=c++17', '-O1', '-Wall', '-I', str (SOURCES), str (driver),
            str (SOURCES / 'OnlineCheckRules.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Run (self, commands: str) -> str:
        return subprocess.run ([str (self.binary)], input = commands, check = True, capture_output = True,
            text = True).stdout

    def Due (self, setting: str, last: float, now: float = NOW) -> bool:
        return self.Run (f'due {setting} {last!r} {now!r}\n').strip () == '1'

    def Set (self, text: str, value: str, key: str = 'onlineChecks') -> str:
        output = self.Run (f'set {key} {value}\n{text}\nend\n')
        return output[:-len ('\n---\n')]

    def testUpdateChannel (self):
        # Only "beta" is the Beta channel: a missing, misspelt or unknown value stays with the releases.
        output = subprocess.run ([str (self.binary)], input = 'channel beta\nchannel stable\nchannel -\nchannel Betta\n', check = True,
            capture_output = True, text = True).stdout.split ()
        self.assertEqual (output, ['beta', 'stable', 'stable', 'stable'])

    def test_setting_names (self):
        for value, name in [('everyStart', 'everyStart'), ('daily', 'daily'), ('onRequest', 'onRequest'),
                            ('-', 'daily'), ('EveryStart', 'daily'), ('never', 'daily')]:
            with self.subTest (value):
                self.assertEqual (self.Run (f'name {value}\n').strip (), name)

    def test_every_start_always_goes_online (self):
        self.assertTrue (self.Due ('everyStart', NOW - 1))
        self.assertTrue (self.Due ('everyStart', 0))

    def test_on_request_never_goes_online_by_itself (self):
        self.assertFalse (self.Due ('onRequest', 0))
        self.assertFalse (self.Due ('onRequest', NOW - 1000 * HOUR))

    def test_daily (self):
        self.assertTrue (self.Due ('daily', 0), 'never checked')
        self.assertFalse (self.Due ('daily', NOW - 1 * HOUR))
        self.assertFalse (self.Due ('daily', NOW - 19.9 * HOUR))
        self.assertTrue (self.Due ('daily', NOW - 20 * HOUR), 'yesterday, a little later than today')
        self.assertTrue (self.Due ('daily', NOW - 30 * 24 * HOUR))
        self.assertTrue (self.Due ('daily', NOW + 5 * HOUR), 'the clock was set back')
        self.assertTrue (self.Due ('-', 0), 'daily is the default')
        self.assertFalse (self.Due ('-', NOW - HOUR))

    def test_replaces_the_value_and_keeps_the_rest (self):
        text = '{\n    "repositories": [\n        { "repoOwner": "x", "onlineChecks": "nested" }\n    ],\n    "onlineChecks": "daily",\n    "uvLocation": ""\n}'
        result = self.Set (text, 'onRequest')
        self.assertEqual (result, text.replace ('"onlineChecks": "daily"', '"onlineChecks": "onRequest"'))
        self.assertEqual (json.loads (result)['repositories'][0]['onlineChecks'], 'nested', 'only the top-level member')

    def test_replaces_a_value_of_another_type (self):
        self.assertEqual (json.loads (self.Set ('{"onlineChecks": [1, {"a": "}"}], "b": true}', 'daily')),
            {'onlineChecks': 'daily', 'b': True})
        self.assertEqual (json.loads (self.Set ('{"onlineChecks": null}', 'everyStart')), {'onlineChecks': 'everyStart'})

    def test_adds_the_member_first_with_the_file_s_indentation (self):
        text = '{\n    "repositories": [],\n    "askUpdatingAddOnBeforeEachExecution": false\n}\n'
        result = self.Set (text, 'everyStart')
        self.assertEqual (result, '{\n    "onlineChecks": "everyStart",\n    "repositories": [],\n    "askUpdatingAddOnBeforeEachExecution": false\n}\n')
        tabs = self.Set ('{\n\t"a": 1\n}', 'daily')
        self.assertEqual (tabs, '{\n\t"onlineChecks": "daily",\n\t"a": 1\n}')

    def test_adds_to_a_one_line_and_an_empty_object (self):
        self.assertEqual (self.Set ('{"a": 1}', 'daily'), '{"onlineChecks": "daily", "a": 1}')
        self.assertEqual (json.loads (self.Set ('{}', 'daily')), {'onlineChecks': 'daily'})
        self.assertEqual (json.loads (self.Set (' { \n } ', 'onRequest')), {'onlineChecks': 'onRequest'})

    def test_keeps_a_byte_order_mark (self):
        result = self.Set ('﻿{"a": 1}', 'daily')
        self.assertTrue (result.startswith ('﻿{"onlineChecks"'))

    def test_strings_with_quotes_and_braces_are_skipped (self):
        text = '{"a": "x\\"}{,", "onlineChecks": "daily", "b": "]"}'
        self.assertEqual (json.loads (self.Set (text, 'onRequest')), {'a': 'x"}{,', 'onlineChecks': 'onRequest', 'b': ']'})

    def test_refuses_what_is_no_object (self):
        for text in ['', '[]', '"x"', '{', '{"a" 1}', '{"a": }', '{"a": 1,}x', '{"a": 1} x', '{a: 1}', '{"a": [1}']:
            with self.subTest (text):
                self.assertEqual (self.Set (text, 'daily'), 'invalid')

    def test_writes_the_value_as_a_json_string (self):
        self.assertEqual (json.loads (self.Set ('{}', 'a"b\\c')), {'onlineChecks': 'a"b\\c'})


if __name__ == '__main__':
    unittest.main ()
