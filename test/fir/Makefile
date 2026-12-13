SRC = benchmarks/*.cpp
INCLUDE = benchmarks/*.hpp
TARGET = bin/test

CXXFLAGS = -std=c++17 -stdlib=libc++ -fPIC -MMD -MP -g -O3 -funsafe-math-optimizations -fno-omit-frame-pointer -Wall -Wextra -Wno-unused-parameter -Wno-vla-extension -march=armv8-a+fp+simd -mmacosx-version-min=11.0

format: $(SRC) $(INCLUDE)
	clang-format -i $(SRC) -i $(INCLUDE)
	clang-format -i benchmarks/*.cpp

baseline:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/baseline.cpp -o bin/baseline
	./bin/baseline

fir4:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4.cpp -o bin/fir4
	./bin/fir4

fir4f:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4f.cpp -o bin/fir4f
	./bin/fir4f

fir4f-simd:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4f-simd.cpp -o bin/fir4f-simd
	./bin/fir4f-simd

fir80:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir80.cpp -o bin/fir80
	./bin/fir64

fir64:  format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir64.cpp -o bin/fir64
	./bin/fir64

benchmark: format
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/baseline.cpp   -o bin/baseline
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4.cpp       -o bin/fir4
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4f.cpp      -o bin/fir4f
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir4f-simd.cpp -o bin/fir4f-simd
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir80.cpp      -o bin/fir80
	clang++ $(CXXFLAGS) -DVALIDATE -I ../sdk -I ../sdk/simd -I ../libs benchmarks/fir64.cpp      -o bin/fir64

	mkdir -p workdir
	hyperfine --warmup 2  --export-markdown ./workdir/fir.md \
              ./bin/baseline ./bin/fir4 ./bin/fir4f ./bin/fir4f-simd ./bin/fir80 ./bin/fir64
