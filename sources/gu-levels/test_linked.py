"""Verify the optional RM handoff without needing local game assets."""
import re
import tempfile
import unittest
from pathlib import Path
import build
import linked


class LinkedTests(unittest.TestCase):
    def test_chain_forwarding(self):
        for variant in build.VARIANTS:
            source = build.assemble_source(variant)
            # Include helpers such as f110 and f118. Looking for a direct
            # call to rm_call_next alone misses guard and melee callbacks.
            graph = {m[1]: set(re.findall(r'call \$([\w.]+)', m[0]))
                     for m in re.finditer(r'^  \(func \$(\w+).*?(?=^  \(func |^  \(table)', source, re.M | re.S)}
            chain = {'rm.rm_call_next'}
            while True:
                previous = len(chain)
                chain.update(name for name, calls in graph.items() if chain & calls)
                if len(chain) == previous:
                    break
            self.assertFalse(linked.PASSIVE & chain)
            self.assertTrue(linked.AROUND <= chain)
            text = linked.linked_source(variant)
            for name in linked.PASSIVE | linked.AROUND:
                wrapper = text.split(f'(func $sb_{name} (param i32)', 1)[1].split('\n  (func ', 1)[0]
                self.assertEqual(wrapper.count('call $rm.rm_call_next'), int(name in linked.AROUND))
                self.assertIn(f'(else (call ${name} (local.get 0)))', wrapper)
            for name in ('save_box', 'save_bag', 'save_state', 'craft', 'registry', 'award'):
                self.assertIn(f'(export "{name}" (func ${name}))', text)

    def test_compile(self):
        with tempfile.TemporaryDirectory() as folder:
            for variant in build.VARIANTS:
                out = Path(folder)/variant
                linked.compile_linked(variant, out)
                self.assertIn('version = 1.0.0', (out/'mod.ini').read_text(encoding='utf-8'))


if __name__ == '__main__':
    unittest.main()
