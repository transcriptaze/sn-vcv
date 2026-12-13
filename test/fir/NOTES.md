# NOTES

|                   |                                 |  Mean Wall Time [ms] | Change   | Factor         |
|:------------------|---------------------------------|---------------------:|---------:|:---------------|
| baseline          | no FIR                          | 674.3 ± 2.7          |          |                |
| fir4              | _textbook_ polyphase            | 11695.4 ± 79.2       | +1634.4% | (17.3x slower) |
| fir4f             | _float_ coefficients            | 5207.1 ± 3.3         | +672.2%  | (7.7x slower)  |
| fir4f-simd        | _float_ coefficients + SIMD     | 2220.7 ± 3.7         | +229.3%  | (3.3x slower)  |
| fir80             | 80 taps/16kHz                   | 1775.1 ± 6.9         | +163.2%  | (2.6x slower)  |
| fir64             | 64 taps/14kHz                   | 1611.6 ± 4.1         | +139.0%  | (2.4x slower)  |

```
Benchmark 1: ./bin/baseline (10 runs)
                mean     ±       σ          min     …     max
  Wall Time    674.3 ms  ±     2.7 ms     670.6 ms  …   679.6 ms
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB
 
Benchmark 2: ./bin/fir4 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time  11695.4 ms  ±    79.2 ms   11577.0 ms  … 11792.5 ms         +1634.4%  (17.3x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -0.9%  
 
Benchmark 3: ./bin/fir4f (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   5207.1 ms  ±     3.3 ms    5202.4 ms  …  5212.2 ms          +672.2%  (7.7x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -0.9%  
 
Benchmark 4: ./bin/fir4f-simd (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   2220.7 ms  ±     3.7 ms    2213.2 ms  …  2225.5 ms          +229.3%  (3.3x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB            0.0%
 
Benchmark 5: ./bin/fir80 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   1775.1 ms  ±     6.9 ms    1769.0 ms  …  1791.0 ms          +163.2%  (2.6x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -1.0%  
 
Benchmark 6: ./bin/fir64 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   1611.6 ms  ±     4.1 ms    1607.3 ms  …  1621.4 ms          +139.0%  (2.4x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB            0.0%
```