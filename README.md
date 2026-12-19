# OpenQASM Assembler

## Project Overview
This project is currently experimenting with converting OPENQASM 2.0 code into an Abstract Syntax Tree (AST). Future directions and goals are still being explored.

## Current Progress
- [x] **Lexing / Tokenizing**: Completed.
- [ ] **Parsing**: In progress (aiming to produce an AST).
- [ ] **Semantic Analysis**: Not yet started.

## Future Directions
Once the parsing and analysis stages are complete, the project will likely branch into one of two directions:
1. **Transpilation**: Translating OpenQASM 2.0 into Python code targeting IBM's Qiskit API.
2. **Simulation**: Simulating quantum circuit execution directly on classical computers.

## Showcase

QAssembler reads an OpenQASM 2.0 file and reports syntax errors with source locations, 
then prints the abstract syntax tree (AST) it built. Run it with `main <file>`.

**Input** (`test.qasm`)

```qasm
OPENQASM 2.0;
include "qelib1.inc";
creg c[1];
qreg q[1];
qreg r[5];
reset r;
reset r[1];
measure q -> c;
measure q -> c[1];
measure q[1] -> c;
measure q[1] -> c[1];
barrier q[0], q[1], q[2];
barrier q, q[1], q;
barrier ;
```

**Output**

```text
----- SourceManager -----
File test.qasm: 222 characters
----- TokenManager -----
OPENQASM
2.0
;
include
qelib1.inc
;
creg
c
[
1
]
;
qreg
q
[
1
]
;
qreg
r
[
5
]
;
reset
r
;
reset
r
[
1
]
;
measure
q
->
c
;
measure
q
->
c
[
1
]
;
measure
q
[
1
]
->
c
;
measure
q
[
1
]
->
c
[
1
]
;
barrier
q
[
0
]
,
q
[
1
]
,
q
[
2
]
;
barrier
q
,
q
[
1
]
,
q
;
barrier
;

----- ErrorManager -----
test.qasm:14:9: error: expected identifier, got ';'
14 | barrier ;
   |         ^

----- AST -----
#0   OpenQASM  tok=0 [OPENQASM]  left=1     right=npos  Version=2.0
#1   Include   tok=3 [include]   left=4     right=npos  
#2   CregDecl  tok=6 [creg]      left=7     right=1     
#3   QregDecl  tok=12 [qreg]     left=13    right=1     
#4   QregDecl  tok=18 [qreg]     left=19    right=5     
#5   QregRef   tok=25 [r]        left=25    right=npos  
#6   Reset     tok=24 [reset]    left=5     right=npos  
#7   QregRef   tok=28 [r]        left=28    right=30    
#8   Reset     tok=27 [reset]    left=7     right=npos  
#9   QregRef   tok=34 [q]        left=34    right=npos  
#10  CregRef   tok=36 [c]        left=36    right=npos  
#11  Measure   tok=33 [measure]  left=9     right=10    
#12  QregRef   tok=39 [q]        left=39    right=npos  
#13  CregRef   tok=41 [c]        left=41    right=43    
#14  Measure   tok=38 [measure]  left=12    right=13    
#15  QregRef   tok=47 [q]        left=47    right=49    
#16  CregRef   tok=52 [c]        left=52    right=npos  
#17  Measure   tok=46 [measure]  left=15    right=16    
#18  QregRef   tok=55 [q]        left=55    right=57    
#19  CregRef   tok=60 [c]        left=60    right=62    
#20  Measure   tok=54 [measure]  left=18    right=19    
#21  QregRef   tok=66 [q]        left=66    right=68    
#22  QregRef   tok=71 [q]        left=71    right=73    
#23  QregRef   tok=76 [q]        left=76    right=78    
#24  Barrier   tok=65 [barrier]  left=0     right=npos  Childs=[21, 22, 23]
#25  QregRef   tok=82 [q]        left=82    right=npos  
#26  QregRef   tok=84 [q]        left=84    right=86    
#27  QregRef   tok=89 [q]        left=89    right=npos  
#28  Barrier   tok=81 [barrier]  left=1     right=npos  Childs=[25, 26, 27]
#29  QregRef   tok=92 [;]        left=npos  right=npos  
#30  Barrier   tok=91 [barrier]  left=2     right=npos  Childs=[29]
#31  Program   tok=0 [OPENQASM]  left=3     right=npos  Childs=[0, 1, 2, 3, 4, 6, 8, 11, 14, 17, 20, 24, 28, 30]

extras:
  $0 = [21, 22, 23]
  $1 = [25, 26, 27]
  $2 = [29]
  $3 = [0, 1, 2, 3, 4, 6, 8, 11, 14, 17, 20, 24, 28, 30]
```
