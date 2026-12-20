# NOTES

Working notes for optimising _sn-vco_ infrastructure.

### benchmarks

| patch         | module                | load                    | configuration                                         |
|---------------|-----------------------|-------------------------|-------------------------------------------------------|
| baseline      | sn-debug              | 18 modules, 16 channels | -                                                     |
| vcv           | VCV VCO               | 18 modules, 16 channels | sine, no FM                                           |
| squinkylabs   | SquinkLabs Basic VCO  | 18 modules, 16 channels | sine, no FM                                           |
| sn-vco        | sn-vco                | 18 modules, 16 channels | k-rate 1/256, no anti-aliasing, no DC blocking        |
| sn-vco_4x1    | sn-vco                | 18 modules, 16 channels | k-rate 1/256, 4x oversampling, 1x IIR, no DC blocking |
| sn-vco_4x2    | sn-vco                | 18 modules, 16 channels | k-rate 1/256, 4x oversampling, 2x IIR, no DC blocking |


|             |                                 | baseline | +SIMD  | +sincos | +sincos_4 |
|-------------|---------------------------------|----------|--------|---------|-----------|
| sn-debug    | triangular, fixed frequency     | 8%       | -      | -       | -         |
| vcv         | VCV VCO                         | 25%      | -      | -       | -         |
| squinkylabs | Squinky Labs VCO                | 12%      | -      | -       | -         |
| sn-vco      | sn VCO, no anti-aliasing        | 34%      | 28.75% | 21.25%  | 28.25%    |
| sn-vco_4x1  | sn VCO, 4x oversampling, 1x IIR | 48.75%   | 40.75% | 43.75%  | 40.0%     |
| sn-vco_4x2  | sn VCO, 4x oversampling, 2x IIR | 49.5%    | 49.75% | 50.0%   | 50.0%     |


### sn-debug

#### 2026-11-08
|                                     | load   | notes                                                                |
|:------------------------------------|--------|----------------------------------------------------------------------|
| baseline                            | 8.5%   | triangular, fixed frequency                                          |
| per-channel α                       | 9.0%   | per channel triangular, fixed frequency                              |
| per-channel α (std::array)          | 8.75%  | per channel triangular, fixed frequency                              |
| per-channel sine                    | 15.0%  | per channel sine, fixed frequency, std::sin                          |
| per-channel sinef                   | 13.75% | per channel sine, fixed frequency, std::sinf                         |
| per-channel sine4                   | 15.5%  | per channel simd::sine, fixed frequency, rack::simd:sin              |
| per-channel sine (fast)             | 10.25% | per channel simd::sine, fixed frequency, polynomial approximation    |
| per-channel sine (lookup)           | 12.25% | per channel simd::sine, fixed frequency, 1024 entry lookup table     |
|                                     |        |                                                                      |
| per-channel sn.υ                    | 22.5%  | per channel sn, fixed frequency, precomputed ζ                       |
| per-channel sn.υ4  (float)          | 24.25% | per channel float_4 sn, fixed frequency, precomputed ζ (float)       |
| per-channel sn.υ4  (double)         | 25.0%  | per channel float_4 sn, fixed frequency, precomputed ζ (float)       |
| per-channel sn.υ4d (double)         | 24.0%  | per channel float_4 sn, fixed frequency, precomputed ζ (double)      |
|                                     |        |                                                                      |

#### 2026-11-29
|                                     | load   | notes                                                                |
|:------------------------------------|--------|----------------------------------------------------------------------|
| per-channel sn.υ                    | 21.5%  | per channel sn,         fixed frequency, precomputed ζ               |
| per-channel sn.υ4 (float)           | 22.5%  | per channel float_4 sn, fixed frequency, precomputed ζ (float)       |
| per-channel sn.υ  (float, sincos)   | 12.75% | per channel sn,         fixed frequency, precomputed ζ, sincos LUT   |
| per-channel sn.υ4 (float, sincos)   | 17.5%  | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT   |
| per-channel sn.υ4 (float, sincos_4) | 19.25% | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4 |

**Notes**
1. sincos breaks dx & dy

#### 2026-12-14
|                                              | load   | notes                                                                                       |
|:---------------------------------------------|--------|---------------------------------------------------------------------------------------------|
| per-channel sn.υ                             | 20.5%  | per channel sn,         fixed frequency, precomputed ζ                                      |
| per-channel sn.υ4 (float)                    | 22.75% | per channel float_4 sn, fixed frequency, precomputed ζ (float)                              |
| per-channel sn.υ  (float, sincos)            | 12.75% | per channel sn,         fixed frequency, precomputed ζ, sincos LUT                          |
| per-channel sn.υ4 (float, sincos)            | 17.0%  | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT                          |
| per-channel sn.υ4 (float, sincos_4)          | 18.25% | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4                        |
| per-channel sn.υ4 (float, sincos_4, FIR_100) | 36.5%  | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 100 tap polyphase FIR |
| per-channel sn.υ4 (float, sincos_4, FIR_80)  | 33.5%  | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 80  tap polyphase FIR |
| per-channel sn.υ4 (float, sincos_4, FIR_64)  | 31.25% | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 64  tap polyphase FIR |

**Notes**
1. Fixed sincos

#### 2026-12-20
|                                              | load   | notes                                                                                        |
|:---------------------------------------------|--------|----------------------------------------------------------------------------------------------|
| per-channel sn.υ                             |        | per channel sn,         fixed frequency, precomputed ζ                                       |
| per-channel sn.υ4 (float)                    |        | per channel float_4 sn, fixed frequency, precomputed ζ (float)                               |
| per-channel sn.υ  (float, sincos)            |        | per channel sn,         fixed frequency, precomputed ζ, sincos LUT                           |
| per-channel sn.υ4 (float, sincos)            |        | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT                           |
| per-channel sn.υ4 (float, sincos_4)          |        | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4                         |
| per-channel sn.υ4 (float, sincos_4, FIR_100) |        | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 100 tap polyphase FIR  |
| per-channel sn.υ4 (float, sincos_4, FIR_80)  |        | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 80  tap polyphase FIR  |
| per-channel sn.υ4 (float, sincos_4, FIR_64)  |        | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 64  tap polyphase FIR  |
| per-channel sn.υ4 (float, sincos_4, IIR)     | 43.75% | per channel float_4 sn, fixed frequency, precomputed ζ, sincos LUT_4, 4 pole Butterworth IIR |

**Notes**
1. Fixed sincos


## R&D

- [sine wave interpolation](https://habr.com/en/articles/1096724)
- [fast polynomials](https://publik-void.github.io/sin-cos-approximations)
- [Bhāskara I's sine approximation formula](https://en.wikipedia.org/wiki/Bh%C4%81skara_I%27s_sine_approximation_formula)
- [Fastest implementation of sine, cosine and square root in C++ (doesn't need to be much accurate)](https://stackoverflow.com/questions/18662261/fastest-implementation-of-sine-cosine-and-square-root-in-c-doesnt-need-to-b)