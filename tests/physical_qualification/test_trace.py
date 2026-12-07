import unittest

from analyze_trace import analyze


class TraceTests(unittest.TestCase):
    def run_trace(self, samples, uncertainty=.0001):
        return analyze(enumerate(samples), 0, uncertainty, 3)

    def test_continuous(self):
        r = self.run_trace([1.001, .999, 1])
        self.assertAlmostEqual(r['peak_to_peak_over_mean_percent'], .2)
        self.assertAlmostEqual(r['michelson_percent'], .1)
        self.assertTrue(r['within_one_percent_screen'])

    def test_floors_and_noise(self):
        self.assertFalse(self.run_trace([1, .00001, 1])['resolved_above_zero'])
        self.assertFalse(self.run_trace([1, 1, 1], .01)['within_one_percent_screen'])

    def test_unusable(self):
        for samples in ([3, 2, 1], [0, 0, 0], [1, float("nan"), 2]):
            with self.assertRaises(ValueError):
                self.run_trace(samples)
        with self.assertRaises(ValueError):
            analyze([(0, 1), (.1, 1), (.3, 1)], 0, .001, 3)
