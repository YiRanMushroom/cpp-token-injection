### 1. Accessors (N structs x 4 fields, get/set each)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T-cb | T-dec |
|---:|---:|---:|---:|---:|
| 100 | 0.29 / 0.29 s, 55 MB | 0.59 / 0.64 s, 123 MB | 0.71 / 0.71 s, 139 MB | 0.70 / 0.72 s, 140 MB |
| 1000 | 2.91 / 2.90 s, 257 MB | 3.00 / 3.26 s, 314 MB | 4.02 / 4.07 s, 369 MB | 4.08 / 4.12 s, 352 MB |
| 10000 | 30.53 / 30.34 s, 1577 MB | 31.41 / 31.42 s, 1481 MB | 39.74 / 39.71 s, 2038 MB | 40.03 / 40.15 s, 2140 MB |
| per item | 3.07 / 3.05 ms, 150 KB | 3.16 / 3.13 ms, 133 KB | 3.97 / 3.96 ms, 190 KB | 3.99 / 4.00 ms, 204 KB |
| cpu slope vs H | 1.0x | 1.0x | 1.3x | 1.3x |

**H**: hand-written getters/setters; **P**: get<I>() via splice of define_static_array (named accessors impossible); **T-cb**: consteval block + queue_injection in the class; **T-dec**: replacing decorator @accessors.

`-ftime-report`, T-cb at N=10000: total 38.01 s (parsing 11.2 s, lang. deferred 0.1 s, opt and generate 26.8 s); top timers: constant expression evaluation 5.1 s, integrated RA 4.7 s, parser struct body 2.7 s, LRA non-specific 2.6 s, callgraph ipa passes 2.2 s.

`-ftime-report`, T-dec at N=10000: total 37.79 s (parsing 11.1 s, lang. deferred 0.1 s, opt and generate 26.6 s); top timers: constant expression evaluation 6.2 s, integrated RA 4.7 s, LRA non-specific 2.6 s, rest of compilation 2.2 s, callgraph ipa passes 2.1 s.

### 2. Enum to string (N enums x 8 enumerators)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T-ns | T-tmpl |
|---:|---:|---:|---:|---:|
| 100 | 0.48 / 0.47 s, 105 MB | 0.66 / 0.65 s, 129 MB | 0.65 / 0.65 s, 134 MB | 0.63 / 0.69 s, 140 MB |
| 1000 | 2.38 / 2.37 s, 250 MB | 3.43 / 3.41 s, 317 MB | 3.05 / 3.32 s, 326 MB | 3.63 / 3.76 s, 329 MB |
| 10000 | 22.33 / 22.51 s, 1500 MB | 33.71 / 33.69 s, 1356 MB | 31.41 / 31.23 s, 1733 MB | 36.69 / 36.57 s, 1965 MB |
| per item | 2.22 / 2.24 ms, 142 KB | 3.36 / 3.36 ms, 118 KB | 3.15 / 3.10 ms, 160 KB | 3.67 / 3.65 ms, 186 KB |
| cpu slope vs H | 1.0x | 1.5x | 1.4x | 1.6x |

**H**: switch per enum; **P**: template for over enumerators_of; **T-ns**: consteval block per enum injects a non-template to_string; **T-tmpl**: function template whose instantiation injects a switch.

`-ftime-report`, T-ns at N=10000: total 29.67 s (parsing 10.6 s, lang. deferred 0.1 s, opt and generate 19.0 s); top timers: constant expression evaluation 5.9 s, integrated RA 3.4 s, LRA non-specific 1.8 s, parser (global) 1.6 s, expand 1.6 s.

`-ftime-report`, T-tmpl at N=10000: total 34.8 s (parsing 15.3 s, lang. deferred 0.1 s, opt and generate 19.4 s); top timers: constant expression evaluation 8.0 s, template instantiation 4.8 s, integrated RA 3.4 s, LRA non-specific 1.9 s, garbage collection 1.7 s.

### 3a. Macro calls (N calls of sq)

Load average before the first compile: 2.1; range over this workload 2.1 to 2.1. Cells: wall / user+sys seconds, peak RSS.

| N | H | F | T-expr | T-raw |
|---:|---:|---:|---:|---:|
| 100 | 0.02 / 0.02 s, 33 MB | 0.02 / 0.01 s, 33 MB | 0.35 / 0.38 s, 109 MB | 0.34 / 0.36 s, 111 MB |
| 1000 | 0.08 / 0.07 s, 39 MB | 0.08 / 0.07 s, 38 MB | 0.46 / 0.46 s, 123 MB | 0.42 / 0.44 s, 121 MB |
| 10000 | 0.71 / 0.69 s, 97 MB | 0.65 / 0.65 s, 85 MB | 1.34 / 1.37 s, 274 MB | 1.22 / 1.32 s, 259 MB |
| per item | 0.07 / 0.07 ms, 7 KB | 0.06 / 0.06 ms, 5 KB | 0.10 / 0.10 ms, 17 KB | 0.09 / 0.10 ms, 16 KB |
| cpu slope vs H | 1.0x | 0.9x | 1.5x | 1.4x |

**H**: expansion written by hand; **F**: constexpr function call; **T-expr**: expression macro sqe!(x), 3 overloads; **T-raw**: raw-token macro sq!(x).

`-ftime-report`, T-expr at N=10000: total 1.39 s (parsing 0.8 s, lang. deferred 0.1 s, opt and generate 0.5 s); top timers: parser function body 0.3 s, integrated RA 0.1 s, constant expression evaluation 0.1 s, template instantiation 0.1 s, LRA non-specific 0.1 s.

`-ftime-report`, T-raw at N=10000: total 1.27 s (parsing 0.7 s, lang. deferred 0.1 s, opt and generate 0.5 s); top timers: parser function body 0.3 s, integrated RA 0.1 s, constant expression evaluation 0.1 s, template instantiation 0.1 s, LRA non-specific 0.1 s.

### 3b. Receiver chains (N/10 sites, chains of 8)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | F | T |
|---:|---:|---:|---:|
| 100 | 0.01 / 0.01 s, 32 MB | 0.02 / 0.01 s, 32 MB | 0.36 / 0.35 s, 108 MB |
| 1000 | 0.02 / 0.02 s, 33 MB | 0.04 / 0.03 s, 39 MB | 0.39 / 0.38 s, 115 MB |
| 10000 | 0.08 / 0.07 s, 41 MB | 0.26 / 0.25 s, 59 MB | 0.64 / 0.63 s, 201 MB |
| per item | 0.01 / 0.01 ms, 1 KB | 0.02 / 0.02 ms, 2 KB | 0.03 / 0.03 ms, 10 KB |
| cpu slope vs H | 1.0x | 4.4x | 5.0x |

**H**: expansion written by hand; **F**: nested constexpr function calls; **T**: receiver chain (x+k).inc!() x8.

`-ftime-report`, T at N=10000: total 0.66 s (parsing 0.6 s, lang. deferred 0.1 s); top timers: parser function body 0.2 s, template instantiation 0.1 s, constant expression evaluation 0.1 s, parser inl. meth. body 0.1 s, preprocessing 0.1 s.

### 3c. println! (N calls)

Load average before the first compile: 3.4; range over this workload 0.9 to 3.4. Cells: wall / user+sys seconds, peak RSS.

| N | H | T | T-cppsyn | T-native-cppsyn | T-native-plain |
|---:|---:|---:|---:|---:|---:|
| 100 | 1.34 / 1.36 s, 192 MB | 1.74 / 1.76 s, 265 MB | 4.46 / 4.50 s, 463 MB | 1.27 / 1.31 s, 228 MB | 1.25 / 1.26 s, 226 MB |
| 1000 | 2.02 / 2.05 s, 263 MB | 6.60 / 6.70 s, 323 MB | 27.68 / 27.95 s, 449 MB | 2.23 / 2.27 s, 300 MB | 1.89 / 1.93 s, 295 MB |
| 10000 | 8.12 / 8.22 s, 368 MB | 63.14 / 63.07 s, 466 MB | 260.15 / 260.07 s*, 631 MB | 9.74 / 9.79 s, 407 MB | 8.92 / 8.81 s, 401 MB |
| per item | 0.68 / 0.69 ms, 12 KB | 6.28 / 6.26 ms, 16 KB | 25.83 / 25.79 ms, 21 KB | 0.83 / 0.84 ms, 12 KB | 0.78 / 0.76 ms, 12 KB |
| cpu slope vs H | 1.0x | 9.1x | 37.6x | 1.2x | 1.1x |

**H**: std::println as the macro would write it; **T**: println! (examples/println.cpp); **T-cppsyn**: the same cppsyn code as a consteval macro; **T-native-cppsyn**: println! calling a native function, cppsyn code in the support library's run-time mode (bench/native/println_dual.hpp); **T-native-plain**: println! calling a native function, plain C++ over the tin C++ layer (bench/native/println_plain.cpp).

`-ftime-report`, H at N=10000: total 12.27 s (parsing 8.6 s, lang. deferred 0.5 s, opt and generate 3.2 s); top timers: constant expression evaluation 7.5 s, integrated RA 0.7 s, template instantiation 0.5 s, parser function body 0.4 s, LRA non-specific 0.4 s.

`-ftime-report`, T at N=10000: total 60.01 s (parsing 58.0 s, lang. deferred 0.3 s, opt and generate 1.7 s); top timers: constant expression evaluation 54.9 s, garbage collection 1.5 s, parser function body 1.1 s, template instantiation 0.4 s, integrated RA 0.3 s.

`-ftime-report`, T-cppsyn at N=10000: total 360.58 s (parsing 356.7 s, lang. deferred 0.7 s, opt and generate 3.2 s); top timers: constant expression evaluation 347.1 s, garbage collection 6.8 s, parser function body 1.7 s, template instantiation 0.9 s, integrated RA 0.6 s.

`-ftime-report`, T-native-cppsyn at N=10000: total 13.15 s (parsing 10.2 s, lang. deferred 0.5 s, opt and generate 2.5 s); top timers: constant expression evaluation 8.3 s, parser function body 0.7 s, template instantiation 0.6 s, integrated RA 0.5 s, garbage collection 0.4 s.

`-ftime-report`, T-native-plain at N=10000: total 11.3 s (parsing 8.7 s, lang. deferred 0.4 s, opt and generate 2.2 s); top timers: constant expression evaluation 7.2 s, parser function body 0.6 s, template instantiation 0.5 s, integrated RA 0.4 s, garbage collection 0.3 s.

### 4. Function template with a dependent macro call (N instantiations)

Load average before the first compile: 2.0; range over this workload 2.0 to 2.0. Cells: wall / user+sys seconds, peak RSS.

| N | H | T |
|---:|---:|---:|
| 100 | 0.04 / 0.04 s, 36 MB | 0.41 / 0.40 s, 113 MB |
| 1000 | 0.33 / 0.32 s, 63 MB | 0.72 / 0.71 s, 148 MB |
| 10000 | 3.34 / 3.35 s, 320 MB | 4.19 / 4.26 s, 464 MB |
| per item | 0.33 / 0.34 ms, 29 KB | 0.39 / 0.39 ms, 36 KB |
| cpu slope vs H | 1.0x | 1.2x |

**H**: template <class T> int dr(T t) { ... t.v ... }; **T**: same with t.getv!() (deferred region).

`-ftime-report`, T at N=10000: total 4.2 s (parsing 0.6 s, lang. deferred 0.6 s, opt and generate 2.9 s); top timers: template instantiation 0.6 s, integrated RA 0.5 s, LRA non-specific 0.3 s, rest of compilation 0.2 s, callgraph ipa passes 0.2 s.

### 5. Token reflections: wrap N function bodies

Load average before the first compile: 3.8; range over this workload 1.9 to 3.8. Cells: wall / user+sys seconds, peak RSS.

| N | H | T-cb | T-dec |
|---:|---:|---:|---:|
| 100 | 0.07 / 0.06 s, 38 MB | 0.47 / 0.45 s, 139 MB | 0.49 / 0.51 s, 140 MB |
| 1000 | 0.73 / 0.64 s, 92 MB | 1.49 / 1.54 s, 241 MB | 1.94 / 1.97 s, 278 MB |
| 10000 | 7.70 / 7.76 s, 548 MB | 24.59 / 24.54 s, 954 MB | 18.12 / 18.19 s, 965 MB |
| per item | 0.77 / 0.79 ms, 52 KB | 2.57 / 2.56 ms, 81 KB | 1.80 / 1.80 ms, 78 KB |
| cpu slope vs H | 1.0x | 3.2x | 2.3x |

**H**: impl + counting wrapper by hand; **T-cb**: consteval block reads the body, injects a counting copy; **T-dec**: replacing decorator @logged (function_body_of).

`-ftime-report`, T-cb at N=10000: total 14.56 s (parsing 8.0 s, lang. deferred 0.1 s, opt and generate 6.5 s); top timers: constant expression evaluation 3.7 s, parser (global) 2.1 s, parser function body 1.5 s, integrated RA 1.2 s, LRA non-specific 0.7 s.

`-ftime-report`, T-dec at N=10000: total 17.28 s (parsing 7.8 s, lang. deferred 0.1 s, opt and generate 9.4 s); top timers: constant expression evaluation 4.3 s, parser function body 1.9 s, integrated RA 1.8 s, LRA non-specific 1.0 s, parser (global) 0.9 s.

### 6. Variant of 40 alternatives, N visit sites with distinct lambdas

Load average before the first compile: 5.2; range over this workload 1.3 to 11.2. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T |
|---:|---:|---:|---:|
| 100 | 30.00 / 29.72 s, 727 MB | 4.21 / 4.23 s, 423 MB | 7.81 / 8.04 s, 382 MB |
| 1000 | 129.98 / 129.79 s, 7167 MB | 37.52 / 36.66 s, 2005 MB | 40.47 / 40.66 s, 1542 MB |
| 10000 | skipped | timeout | 365.19 / 364.54 s*, 13340 MB |
| per item | 111.09 / 111.19 ms, 7327 KB | 37.01 / 36.03 ms, 1800 KB | 36.08 / 35.99 ms, 1342 KB |
| cpu slope vs H | 1.0x | 0.3x | 0.3x |

**H**: std::visit; **P**: template for over the indices; **T**: injected switch (visit1).

`-ftime-report`, T at N=10000: total 292.44 s (parsing 111.2 s, lang. deferred 1.3 s, opt and generate 179.9 s); top timers: template instantiation 87.1 s, integrated RA 29.2 s, garbage collection 24.4 s, callgraph ipa passes 23.3 s, LRA non-specific 15.5 s.

### 7. Derive-style hash (N classes in unordered_set)

Load average before the first compile: 1.6; range over this workload 1.6 to 2.5. Cells: wall / user+sys seconds, peak RSS.

| N | H | P | T | T-lib |
|---:|---:|---:|---:|---:|
| 100 | 6.39 / 6.60 s, 505 MB | 6.82 / 6.90 s, 490 MB | 7.30 / 7.57 s, 500 MB | 8.59 / 8.81 s, 663 MB |
| 1000 | 75.26 / 75.44 s, 4455 MB | 83.66 / 83.11 s, 4490 MB | 79.76 / 79.64 s, 4545 MB | 86.61 / 86.07 s, 4606 MB |
| 10000 | skipped | skipped | skipped | skipped |
| per item | 76.52 / 76.49 ms, 4495 KB | 85.38 / 84.68 ms, 4550 KB | 80.51 / 80.08 ms, 4603 KB | 86.69 / 85.84 ms, 4486 KB |
| cpu slope vs H | 1.0x | 1.1x | 1.0x | 1.1x |

**H**: explicit std::hash specialization per class; **P**: [[=hash_tag{}]] + generic specialization with template for; **T**: @hashable: annotate + hidden friend + generic specialization; **T-lib**: @ti::hashable from support/token_injection.hpp.

`-ftime-report`, T at N=1000: total 75.3 s (parsing 11.3 s, lang. deferred 20.4 s, opt and generate 43.7 s); top timers: template instantiation 26.4 s, integrated RA 6.6 s, callgraph ipa passes 5.4 s, garbage collection 3.7 s, LRA non-specific 3.6 s.

`-ftime-report`, T-lib at N=1000: total 78.91 s (parsing 15.1 s, lang. deferred 20.6 s, opt and generate 43.2 s); top timers: template instantiation 26.3 s, integrated RA 6.5 s, callgraph ipa passes 5.4 s, garbage collection 4.3 s, constant expression evaluation 4.2 s.

### 8. Fixed costs

| TU | wall | user+sys | max RSS | load before |
|---|---:|---:|---:|---:|
| empty TU, -std=c++26 | 0.01 s | 0.00 s | 29 MB | 1.6 |
| empty TU, all feature flags | 0.01 s | 0.01 s | 29 MB | 1.6 |
| #include <meta>, -freflection | 0.32 s | 0.33 s | 96 MB | 1.6 |
| #include <meta>, all feature flags | 0.37 s | 0.37 s | 110 MB | 1.6 |
| <print> <string> <unordered_set> <variant> <vector>, no reflection | 0.87 s | 0.87 s | 181 MB | 1.6 |
| #include <token_injection.hpp>, all flags | 1.88 s | 1.91 s | 316 MB | 1.7 |
| consteval println! (3c T prelude), one call | 1.21 s | 1.22 s | 218 MB | 1.2 |
| println! declared as a native macro, no call (3c T-native prelude) | 0.74 s | 0.75 s | 181 MB | 1.4 |
| the same, one call, println_cppsyn.so | 1.17 s | 1.20 s | 219 MB | 1.3 |
| the same, one call, println_plain.so | 1.19 s | 1.21 s | 219 MB | 1.4 |

