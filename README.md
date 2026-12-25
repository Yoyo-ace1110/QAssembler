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

// comment

qreg q[3];
qreg ancilla[1];
creg c[3];
creg flag[1];

h q[0];
cx q[0], q[1];
cx q[1], q[2];

reset ancilla[0];
h ancilla[0];
cx ancilla[0], q[2];

barrier q[0], q[1], q[2], ancilla[0];

rz(2*pi/3 + pi/6) q[0];
rx(pi/4) q[1];

barrier q[0], q[1], q[2], ancilla[0];

measure ancilla[0] -> flag[0];

if (flag == 1) x q[0];
if (flag == 1) z q[2];

measure q[0] -> c[0];
measure q[1] -> c[1];
measure q[2] -> c[2];

creg d[]; // missing size
```

**Output**

```text
----- SourceManager -----
File test.qasm: 486 characters
----- TokenManager -----
OPENQASM
2.0
;
include
qelib1.inc
;
<...skip>
creg
d
[
]
;

----- ErrorManager -----
test.qasm:35:8: error: expected nninteger, got ']'
35 | creg d[]; // missing size
   |        ^

----- AST -----
#0   OpenQASM     tok=0 [OPENQASM]   left=1     right=npos  Version=2.0
#1   Include      tok=3 [include]    left=4     right=npos  
#2   QregDecl     tok=6 [qreg]       left=7     right=3     
#3   QregDecl     tok=12 [qreg]      left=13    right=1     
#4   CregDecl     tok=18 [creg]      left=19    right=3     
#5   CregDecl     tok=24 [creg]      left=25    right=1     
#6   ExprList     tok=31 [q]         left=0     right=npos  
#7   QregRef      tok=31 [q]         left=31    right=33    
#8   QregRefList  tok=31 [q]         left=1     right=npos  Childs=[7]
#9   GateCall     tok=30 [h]         left=6     right=8     
#10  ExprList     tok=37 [q]         left=2     right=npos  
#11  QregRef      tok=37 [q]         left=37    right=39    
#12  QregRef      tok=42 [q]         left=42    right=44    
#13  QregRefList  tok=37 [q]         left=3     right=npos  Childs=[11, 12]
#14  GateCall     tok=36 [cx]        left=10    right=13    
#15  ExprList     tok=48 [q]         left=4     right=npos  
#16  QregRef      tok=48 [q]         left=48    right=50    
#17  QregRef      tok=53 [q]         left=53    right=55    
#18  QregRefList  tok=48 [q]         left=5     right=npos  Childs=[16, 17]
#19  GateCall     tok=47 [cx]        left=15    right=18    
#20  QregRef      tok=59 [ancilla]   left=59    right=61    
#21  Reset        tok=58 [reset]     left=20    right=npos  
#22  ExprList     tok=65 [ancilla]   left=6     right=npos  
#23  QregRef      tok=65 [ancilla]   left=65    right=67    
#24  QregRefList  tok=65 [ancilla]   left=7     right=npos  Childs=[23]
#25  GateCall     tok=64 [h]         left=22    right=24    
#26  ExprList     tok=71 [ancilla]   left=8     right=npos  
#27  QregRef      tok=71 [ancilla]   left=71    right=73    
#28  QregRef      tok=76 [q]         left=76    right=78    
#29  QregRefList  tok=71 [ancilla]   left=9     right=npos  Childs=[27, 28]
#30  GateCall     tok=70 [cx]        left=26    right=29    
#31  QregRef      tok=82 [q]         left=82    right=84    
#32  QregRef      tok=87 [q]         left=87    right=89    
#33  QregRef      tok=92 [q]         left=92    right=94    
#34  QregRef      tok=97 [ancilla]   left=97    right=99    
#35  QregRefList  tok=82 [q]         left=10    right=npos  Childs=[31, 32, 33, 34]
#36  Barrier      tok=81 [barrier]   left=35    right=npos  
#37  Number       tok=104 [2]        left=npos  right=npos  
#38  Pi           tok=106 [pi]       left=npos  right=npos  
#39  Mul          tok=105 [*]        left=37    right=38    
#40  Number       tok=108 [3]        left=npos  right=npos  
#41  Div          tok=107 [/]        left=39    right=40    
#42  Pi           tok=110 [pi]       left=npos  right=npos  
#43  Number       tok=112 [6]        left=npos  right=npos  
#44  Div          tok=111 [/]        left=42    right=43    
#45  Add          tok=109 [+]        left=41    right=44    
#46  ExprList     tok=103 [(]        left=11    right=npos  
#47  QregRef      tok=114 [q]        left=114   right=116   
#48  QregRefList  tok=114 [q]        left=12    right=npos  Childs=[47]
#49  GateCall     tok=102 [rz]       left=46    right=48    
#50  Pi           tok=121 [pi]       left=npos  right=npos  
#51  Number       tok=123 [4]        left=npos  right=npos  
#52  Div          tok=122 [/]        left=50    right=51    
#53  ExprList     tok=120 [(]        left=13    right=npos  
#54  QregRef      tok=125 [q]        left=125   right=127   
#55  QregRefList  tok=125 [q]        left=14    right=npos  Childs=[54]
#56  GateCall     tok=119 [rx]       left=53    right=55    
#57  QregRef      tok=131 [q]        left=131   right=133   
#58  QregRef      tok=136 [q]        left=136   right=138   
#59  QregRef      tok=141 [q]        left=141   right=143   
#60  QregRef      tok=146 [ancilla]  left=146   right=148   
#61  QregRefList  tok=131 [q]        left=15    right=npos  Childs=[57, 58, 59, 60]
#62  Barrier      tok=130 [barrier]  left=61    right=npos  
#63  QregRef      tok=152 [ancilla]  left=152   right=154   
#64  CregRef      tok=157 [flag]     left=157   right=159   
#65  Measure      tok=151 [measure]  left=63    right=64    
#66  ExprList     tok=169 [q]        left=16    right=npos  
#67  QregRef      tok=169 [q]        left=169   right=171   
#68  QregRefList  tok=169 [q]        left=17    right=npos  Childs=[67]
#69  GateCall     tok=168 [x]        left=66    right=68    
#70  Condition    tok=164 [flag]     left=164   right=166   
#71  If           tok=162 [if]       left=70    right=69    
#72  ExprList     tok=181 [q]        left=18    right=npos  
#73  QregRef      tok=181 [q]        left=181   right=183   
#74  QregRefList  tok=181 [q]        left=19    right=npos  Childs=[73]
#75  GateCall     tok=180 [z]        left=72    right=74    
#76  Condition    tok=176 [flag]     left=176   right=178   
#77  If           tok=174 [if]       left=76    right=75    
#78  QregRef      tok=187 [q]        left=187   right=189   
#79  CregRef      tok=192 [c]        left=192   right=194   
#80  Measure      tok=186 [measure]  left=78    right=79    
#81  QregRef      tok=198 [q]        left=198   right=200   
#82  CregRef      tok=203 [c]        left=203   right=205   
#83  Measure      tok=197 [measure]  left=81    right=82    
#84  QregRef      tok=209 [q]        left=209   right=211   
#85  CregRef      tok=214 [c]        left=214   right=216   
#86  Measure      tok=208 [measure]  left=84    right=85    
#87  CregDecl     tok=219 [creg]     left=220   right=npos  
#88  Program      tok=0 [OPENQASM]   left=20    right=npos  Childs=[0, 1, 2, 3, 4, 5, 9, 14, 19, 21, 25, 30, 36, 49, 56, 62, 65, 71, 77, 80, 83, 86, 87]

extras:
  $0  = []
  $1  = [7]
  $2  = []
  $3  = [11, 12]
  $4  = []
  $5  = [16, 17]
  $6  = []
  $7  = [23]
  $8  = []
  $9  = [27, 28]
  $10 = [31, 32, 33, 34]
  $11 = [45]
  $12 = [47]
  $13 = [52]
  $14 = [54]
  $15 = [57, 58, 59, 60]
  $16 = []
  $17 = [67]
  $18 = []
  $19 = [73]
  $20 = [0, 1, 2, 3, 4, 5, 9, 14, 19, 21, 25, 30, 36, 49, 56, 62, 65, 71, 77, 80, 83, 86, 87]

----- AST tree -----
Program  #88
  OpenQASM 2.0  #0
  Include "qelib1.inc"  #1
  QregDecl q[3]  #2
  QregDecl ancilla[1]  #3
  CregDecl c[3]  #4
  CregDecl flag[1]  #5
  GateCall h  #9
    ExprList  #6
    QregRefList  #8
      QregRef q[0]  #7
  GateCall cx  #14
    ExprList  #10
    QregRefList  #13
      QregRef q[0]  #11
      QregRef q[1]  #12
  GateCall cx  #19
    ExprList  #15
    QregRefList  #18
      QregRef q[1]  #16
      QregRef q[2]  #17
  Reset  #21
    QregRef ancilla[0]  #20
  GateCall h  #25
    ExprList  #22
    QregRefList  #24
      QregRef ancilla[0]  #23
  GateCall cx  #30
    ExprList  #26
    QregRefList  #29
      QregRef ancilla[0]  #27
      QregRef q[2]  #28
  Barrier  #36
    QregRefList  #35
      QregRef q[0]  #31
      QregRef q[1]  #32
      QregRef q[2]  #33
      QregRef ancilla[0]  #34
  GateCall rz  #49
    ExprList  #46
      Add  #45
        Div  #41
          Mul  #39
            Number 2  #37
            Pi  #38
          Number 3  #40
        Div  #44
          Pi  #42
          Number 6  #43
    QregRefList  #48
      QregRef q[0]  #47
  GateCall rx  #56
    ExprList  #53
      Div  #52
        Pi  #50
        Number 4  #51
    QregRefList  #55
      QregRef q[1]  #54
  Barrier  #62
    QregRefList  #61
      QregRef q[0]  #57
      QregRef q[1]  #58
      QregRef q[2]  #59
      QregRef ancilla[0]  #60
  Measure  #65
    QregRef ancilla[0]  #63
    CregRef flag[0]  #64
  If  #71
    Condition flag == flag  #70
    GateCall x  #69
      ExprList  #66
      QregRefList  #68
        QregRef q[0]  #67
  If  #77
    Condition flag == flag  #76
    GateCall z  #75
      ExprList  #72
      QregRefList  #74
        QregRef q[2]  #73
  Measure  #80
    QregRef q[0]  #78
    CregRef c[0]  #79
  Measure  #83
    QregRef q[1]  #81
    CregRef c[1]  #82
  Measure  #86
    QregRef q[2]  #84
    CregRef c[2]  #85
  CregDecl d[npos]  #87
```
