import RPLab as rp


fa = rp.getFilterArray("ExampleIIR")

f0 = fa.filters[0]

f0.type = rp.FilterType.ALLPASS

f0.params.cqg.cutoff = 10000.0
f0.params.cqg.gain = 10.0
f0.params.cqg.Qfactor = 1.0

fa.filters[1].type = rp.FilterType.LOWPASS
fa.filters[1].params.rap.cutoff = 1000.0
fa.filters[1].params.rap.Qfactor = 0.707