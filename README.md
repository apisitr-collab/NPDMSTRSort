# NPDMSTRSort: Parallel String Sorting Algorithm

This repository contains a C implementation of a parallel string sorting algorithm. The project is designed for high-performance sorting of structured string data and has been evaluated on multi-core architectures, including Apple M2 and Intel Xeon environments.

## Overview

The core algorithm is encapsulated in a single header file and is invoked via the `ParSort` function. It processes records consisting of a fixed-size character array and dynamically allocated strings.

### Data Structure

The algorithm sorts arrays of the following structure:

```c
typedef struct {
    char col1[11];
    char* col2;
    char* col3;
} DataRow;