"""Tests of archicad-addon/Sources/RecordingBudget.cpp: the limits of a recording of the palette's recorder. A recording
keeps at most 10000 commands and 64 MB; an answer larger than 4 MB is left out but its command is kept; and once one
command was left out, so are all later ones, so a recording never has a gap.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none), as C++14 like the oldest Archicad version Tapir builds for, and drive it through a
small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import pathlib
import subprocess
import tempfile
import unittest

from test_filter_pattern import FindCompiler

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

MB = 1024 * 1024

# Each input line is "<commandBytes> <answerBytes> <times>", or "reset"; for each line the program prints what the
# last Admit answered (K keep, A keep without the answer, R refuse), then the count, the bytes and the truncated flag.
DRIVER = r'''
#include "RecordingBudget.hpp"
#include <iostream>
#include <string>

int main ()
{
    std::cout << Recorder::MaxCommands << " " << Recorder::MaxRecordingBytes << " " << Recorder::MaxAnswerBytes << "\n";
    Recorder::RecordingBudget budget;
    std::string word;
    while (std::cin >> word) {
        char answer = '-';
        if (word == "reset") {
            budget.Reset ();
        } else {
            size_t commandBytes = std::stoull (word);
            size_t answerBytes = 0;
            size_t times = 0;
            std::cin >> answerBytes >> times;
            for (size_t i = 0; i < times; ++i) {
                switch (budget.Admit (commandBytes, answerBytes)) {
                    case Recorder::Admission::Keep:              answer = 'K'; break;
                    case Recorder::Admission::KeepWithoutAnswer: answer = 'A'; break;
                    case Recorder::Admission::Refuse:            answer = 'R'; break;
                }
            }
        }
        std::cout << answer << " " << budget.Count () << " " << budget.Bytes () << " " << (budget.IsTruncated () ? 1 : 0) << "\n";
    }
    return 0;
}
'''


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class RecordingBudgetTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'budget'
        subprocess.run ([FindCompiler (), '-std=c++14', '-O1', '-Wall', '-Wextra', '-Werror', '-I', str (SOURCES),
            str (driver), str (SOURCES / 'RecordingBudget.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Run (self, *lines: str) -> list:
        output = subprocess.run ([str (self.binary)], input = '\n'.join (lines) + '\n', check = True,
            capture_output = True, text = True).stdout.splitlines ()
        self.assertEqual (output[0], f'10000 {64 * MB} {4 * MB}', 'the limits the palette, the schemas and the saver name')
        return output[1:]

    def test_commands_are_kept_with_their_answers (self):
        self.assertEqual (self.Run ('100 200 3'), ['K 3 900 0'])

    def test_the_10001st_command_is_left_out (self):
        self.assertEqual (self.Run ('10 10 10000', '10 10 1'), ['K 10000 200000 0', 'R 10000 200000 1'])

    def test_an_answer_over_4_mb_is_left_out_but_its_command_is_kept (self):
        self.assertEqual (self.Run (f'100 {4 * MB} 1'), [f'K 1 {4 * MB + 100} 0'], '4 MB exactly is kept')
        self.assertEqual (self.Run (f'100 {4 * MB + 1} 1', '100 50 1'), ['A 1 100 0', 'K 2 250 0'])

    def test_the_recording_stops_at_64_mb (self):
        # 16 answers of 4 MB fill 64 MB less the commands' 16 * 100 bytes; the next command does not fit.
        self.assertEqual (self.Run (f'100 {4 * MB - 100} 16', '1 0 1'), [f'K 16 {64 * MB} 0', f'R 16 {64 * MB} 1'])

    def test_nothing_is_kept_after_a_command_was_left_out (self):
        # A small command after one that did not fit is left out too: the recording has no gap.
        self.assertEqual (self.Run (f'{60 * MB} 0 1', f'{5 * MB} 0 1', '10 0 1'),
            [f'K 1 {60 * MB} 0', f'R 1 {60 * MB} 1', f'R 1 {60 * MB} 1'])

    def test_reset_starts_a_new_recording (self):
        self.assertEqual (self.Run ('10 10 10001', 'reset', '10 10 1'),
            ['R 10000 200000 1', '- 0 0 0', 'K 1 20 0'])


if __name__ == '__main__':
    unittest.main ()
