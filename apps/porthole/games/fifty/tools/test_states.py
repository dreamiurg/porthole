#!/usr/bin/env python3
"""The ledger check turns down what it should: a fact with no source, a missing fact or clue, a state that gives itself away."""

import tomllib
import unittest

from states import LEDGER, problems


class Ledger(unittest.TestCase):
    def setUp(self):
        self.states = tomllib.loads(LEDGER.read_text())["state"]
        self.maine = next(s for s in self.states if s["name"] == "Maine")

    def refused(self, why):
        self.assertTrue(any(line.startswith("Maine") and why in line for line in problems(self.states)))

    def test_as_it_is(self):
        self.assertEqual(list(problems(self.states)), [])

    def test_a_fact_needs_a_source(self):
        del self.maine["fact"][1]["source"]
        self.refused("source")

    def test_and_the_day_it_was_read(self):
        del self.maine["fact"][0]["checked"]
        self.refused("no day it was read")

    def test_two_facts_and_three_clues(self):
        self.maine["clue"].pop(1)
        self.refused("two facts and three clues")

    def test_a_clue_does_not_name_the_state(self):
        self.maine["clue"][1]["text"] = "Lobsters love Maine."
        self.refused("names it")

    def test_a_clue_places_it_by_states_it_touches(self):
        self.maine["clue"][2]["text"] = "I sit right above Texas."
        self.refused("does not touch Texas")


if __name__ == "__main__":
    unittest.main()
