# NOTES

|                   |                                 | error | Mean Wall Time [ms] | Change   | Factor         |
|:------------------|---------------------------------|-------|--------------------:|---------:|:---------------|
| baseline          | triangular ramp                 | -     | 167.4 ± 1.1         |          |                |
| sn4               | rack::simd::sin/cos             | -     | 2120.1 ± 8.3        | +1166.3% | (12.7x slower) |
| sn4d              | rack::simd::sin/cos (double)    | 1e-7  | 1743.2 ± 3.4        | +941.2%  | (10.4x slower) |
| sn4_sincos        | sincos lookup                   | 1e-6  | 2016.4 ± 3.7        | +1104.4% | (12.0x slower) |
| sn4_sincos_uint32 | sincos lookup, uint32 phase     | 1e-6  | 1562.1 ± 1.7        | +833.1%  | (9.3x slower)  |
| sn4_sincos4       | 4-wide lookup, uint32 phase     | 1e-6  | 1716.5 ± 1.8        | +925.3%  | (10.3x slower) |

```
Benchmark 1: ./bin/baseline (17 runs)
                mean     ±       σ          min     …     max
  Wall Time    167.4 ms  ±     1.1 ms     165.2 ms  …   169.6 ms
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB
 
Benchmark 2: ./bin/sn4 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   2120.1 ms  ±     8.3 ms    2107.3 ms  …  2131.7 ms         +1166.3%  (12.7x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -0.8%  
 
Benchmark 3: ./bin/sn4d (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   1743.2 ms  ±     3.4 ms    1739.3 ms  …  1749.3 ms          +941.2%  (10.4x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -0.8%  
 
Benchmark 4: ./bin/sn4_sincos (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   2016.4 ms  ±     3.7 ms    2009.2 ms  …  2024.0 ms         +1104.4%  (12.0x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           +0.1%  
 
Benchmark 5: ./bin/sn4_sincos_uint32 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   1562.1 ms  ±     1.7 ms    1559.1 ms  …  1564.1 ms          +833.1%  (9.3x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           +0.9%  
 
Benchmark 6: ./bin/sn4_sincos4 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time   1716.5 ms  ±     1.8 ms    1713.9 ms  …  1719.2 ms          +925.3%  (10.3x slower)
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           +0.1%  
 
```

## sincos
|                   | Mean Wall Time [s] | Change | Factor |
|:------------------|-------------------:|-------:|:-------|
| sn4_sincos        | 1.980 ± 0.007      |        |        |
| sn4_sincos_uint32 | 1.547 ± 0.004      | -21.9% |        |
| sn4_sincos4       | 1.704 ± 0.002      | -14.0% |        |

```
Benchmark 1: ./bin/sn4_sincos (10 runs)
                mean     ±       σ          min     …     max
  Wall Time    1.980 s   ±   0.007 s      1.967 s   …   1.990 s
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB
 
Benchmark 2: ./bin/sn4_sincos_uint32 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time    1.547 s   ±   0.004 s      1.540 s   …   1.553 s            -21.9%  
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           +0.8%  
 
Benchmark 3: ./bin/sn4_sincos4 (10 runs)
                mean     ±       σ          min     …     max
  Wall Time    1.704 s   ±   0.002 s      1.701 s   …   1.706 s            -14.0%  
  Memory         1.7 MiB ±     0.0 MiB      1.7 MiB …     1.7 MiB           -0.1%  
 
```