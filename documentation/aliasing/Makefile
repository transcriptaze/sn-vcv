FS ?= 48000
F0 ?= 18000
TAPS ?= 100
WINDOW ?= blackman

format: 
	yapf -ri .

biquad:
	python3 IIR-biquad-16kHz-44100.py


butterworth:
	python3 IIR-Butterworth-16kHz.py    > workfiles/butterworth_16kHz.h
	python3 IIR-Butterworth-12.5kHz.py  > workfiles/butterworth_12.5kHz.h

FIR:
	python3 FIR.py --fs=$(FS) --fc=$(F0) --taps=$(TAPS) --window=$(WINDOW) --plot

FIR4x:
	python3 FIR4x.py --fs=$(FS) --fc=$(F0) --taps=$(TAPS) --window=$(WINDOW) --plot
