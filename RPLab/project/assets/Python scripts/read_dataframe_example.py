import numpy as np

import RPLab as rp

df = rp.getDataFrame("/steering_without_red_pitaya_20260428_171721_Traces")

rp.println(df.columns)
rp.println(df.nrows)
rp.println(df.ncols)
#rp.println(df.shape)

rp.print(df[" Frequency (Hz)"])