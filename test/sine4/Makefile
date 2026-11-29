SRC = benchmarks/*.cpp
INCLUDE = benchmarks/*.hpp
TARGET = bin/test

CXXFLAGS = -std=c++17 -stdlib=libc++ -fPIC -MMD -MP -g -O3 -funsafe-math-optimizations -fno-omit-frame-pointer -Wall -Wextra -Wno-unused-parameter -Wno-vla-extension -march=armv8-a+fp+simd -mmacosx-version-min=11.0

format: $(SRC) $(INCLUDE)
	clang-format -i $(SRC) -i $(INCLUDE)
	clang-format -i benchmarks/*.cpp

baseline:  format
	clang++ $(CXXFLAGS) benchmarks/baseline.cpp -o bin/baseline
	./bin/baseline

sn4:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4.cpp -o bin/sn4
	./bin/sn4

sn4d:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4d.cpp -o bin/sn4d
	./bin/sn4d

sn4-sincos:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos.cpp -o bin/sn4_sincos
	./bin/sn4_sincos

sn4-sincos-uint32:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos_uint32.cpp -o bin/sn4_sincos_uint32
	./bin/sn4_sincos_uint32

sn4-sincos4:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos4.cpp -o bin/sn4_sincos4
	./bin/sn4_sincos4

benchmark: format
	clang++ $(CXXFLAGS) benchmarks/baseline.cpp -o bin/baseline
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4.cpp               -o bin/sn4
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4d.cpp              -o bin/sn4d
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos.cpp        -o bin/sn4_sincos
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos_uint32.cpp -o bin/sn4_sincos_uint32
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos4.cpp       -o bin/sn4_sincos4

	mkdir -p workdir
	hyperfine --warmup 2  --export-markdown ./workdir/sine4.md \
              ./bin/baseline ./bin/sn4 ./bin/sn4d \
              ./bin/sn4_sincos ./bin/sn4_sincos_uint32 ./bin/sn4_sincos4

benchmark2: format
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos.cpp        -o bin/sn4_sincos
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos_uint32.cpp -o bin/sn4_sincos_uint32
	clang++ $(CXXFLAGS) -I ../sdk -I ../sdk/simd -I ../libs benchmarks/sn4_sincos4.cpp       -o bin/sn4_sincos4

	mkdir -p workdir
	hyperfine --warmup 2  --export-markdown ./workdir/debug.md \
              ./bin/sn4_sincos ./bin/sn4_sincos_uint32 ./bin/sn4_sincos4
