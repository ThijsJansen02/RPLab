from typing import Any, Iterator, overload
import numpy as np

def print(obj: Any) -> None: ...
def println(obj: Any) -> None: ...

class FilterType:
    LOWPASS: FilterType
    HIGHPASS: FilterType
    BANDSTOP: FilterType
    COMPLEX: FilterType
    ALLPASS: FilterType
    NOTCH: FilterType
    RESONANCE_ANTI_RESONANCE: FilterType
    COEFFICIENTS: FilterType


class CQG:
    cutoff: float
    gain: float
    Qfactor: float


class RAP:
    cutoff: float
    Qfactor: float
    a_cutoff: float
    a_Qfactor: float


class Params:
    cqg: CQG
    rap: RAP


class IIRFilter:
    type: FilterType
    params: Params


class IIRfilterarray:
    @overload
    def __getitem__(self, index: int) -> IIRFilter: ...

    @overload
    def __getitem__(self, index: slice) -> list[IIRFilter]: ...

    def __setitem__(self, index: int, value: IIRFilter) -> None: ...

    def __len__(self) -> int: ...

    def __iter__(self) -> Iterator[IIRFilter]: ...

class FilterArray:
    filters: IIRfilterarray


def getFilterArray(name: str) -> FilterArray: ...

class DataFrame:
    @property
    def columns(self) -> list[str]: ...

    @property
    def nrows(self) -> int: ...

    @property
    def ncols(self) -> int: ...

    @property
    def shape(self) -> tuple[int, int]: ...

    @overload
    def __getitem__(self, index: int) -> np.ndarray: ...

    @overload
    def __getitem__(self, name: str) -> np.ndarray: ...

    def to_numpy(self) -> np.ndarray: ...

def getDataFrame(name: str) -> DataFrame: ...