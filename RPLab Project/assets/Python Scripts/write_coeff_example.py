import RPLab as rp


fa = rp.getFilterArray("ExampleIIR")

f0 = fa.filters[0]

f0.type = rp.FilterType.NOTCH
f0.params.cqg.cutoff = 20000.0
f0.params.cqg.gain = 10
f0.params.cqg.Qfactor = 10.0


fa.filters[1].type = rp.FilterType.LOWPASS
fa.filters[1].params.rap.cutoff = 1000.0
fa.filters[1].params.rap.Qfactor = 0.707