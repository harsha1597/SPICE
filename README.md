# SPICE-Lite

**SPICE-Lite** is a lightweight, high-performance C++ circuit simulator designed for large-scale linear RC networks. It utilizes **Modified Nodal Analysis (MNA)** and a custom **Compressed Sparse Row (CSR)** matrix engine to efficiently solve circuit equations.

## Features

- **Sparse Matrix Engine**: Custom CSR implementation reduces memory usage by ~60% compared to dense formulations.
- **Custom Solver**: Optimized Sparse LU Factorization (Doolittle decomposition) for diagonally dominant systems.
- **Transient Analysis**: Implements the **Trapezoidal Rule** for stable numerical integration of capacitors.
- **Parallelization**: **OpenMP**-accelerated matrix stamping for fast assembly of large systems.
- **Validation**: Verified against **NGSPICE** with sub-mV accuracy on random RC networks.

## Supported Components

- **Resistors** (`R`)
- **Capacitors** (`C`)
- **Voltage Sources** (`V`) - Supports DC and PULSE (transient).
- **Current Sources** (`I`)

## Build Instructions

### Prerequisites
- C++17 compliant compiler (GCC/Clang)
- CMake (3.10+)
- OpenMP (optional, for parallelization)

### Building
```bash
mkdir build
cd build
cmake ..
make
```

## Usage

Run the simulator with a SPICE-formatted netlist:

```bash
./spice_lite path/to/circuit.cir
```

### Example Netlist
```spice
* Simple RC Circuit
V1 1 0 PULSE 0 5 1u 1u 1u 50u 100u
R1 1 2 1k
C1 2 0 1n
.TRAN 1u 100u
```

## Validation

To run the validation suite (requires Python 3 and NGSPICE):

```bash
python3 tests/validation_scripts/validate.py
```

## License
MIT License
