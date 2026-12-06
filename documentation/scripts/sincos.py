import math
import numpy as np

# K = 1.0 / 2147483646.0;
K = np.float32(1.0)
N = 2048

def init_table() -> list[tuple[np.float32, np.float32]]:
    i = 0
    while i < N:
        print(f"    ", end="")
        for j in range(4):
            a = 2.0 * math.pi * i / N
            s = np.float32(math.sin(a) * float(K))
            c = np.float32(math.cos(a) * float(K))

            print(f"{{ {float(s): .9e}, {float(c): .9e} }},", end="")
        
            i += 1
        print()

if __name__ == "__main__":
    init_table()