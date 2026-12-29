# OpenQASM Assembler

## Project Overview
This project parses OPENQASM 2.0 source code into an Abstract Syntax Tree (AST). Lexing and parsing are complete; the next stages are semantic analysis and the optimization of an intermediate representation. The final goal is still being explored.

## Current Progress
- [x] **Lexing / Tokenizing**: Completed.
- [x] **Parsing**: Completed. The whole OpenQASM 2.0 syntax is parsed into a flat AST, and error recovery lets a single run report many syntax errors.
- [ ] **Semantic Analysis**: Not yet started.
- [ ] **Intermediate Code Optimization**: Not yet started.

## Planned Stages

### Semantic Analysis
The parser only checks the *shape* of a program. This stage will check its *meaning*:
- **Names**: every register, gate and gate parameter that is used must be declared, and no name may be declared twice.
- **Gate calls**: the number of parameters and qubits must match the declaration, and a gate may not call itself.
- **Registers**: indices must be inside the register, and both sides of a `measure` must have the same size.
- **Includes**: loading `qelib1.inc` and other files, and detecting circular includes.
- **Values**: register sizes and the number in an `if` condition must be in a valid range.

### Intermediate Code Optimization
The checked AST will be lowered into a simpler intermediate representation, so that optimizations can run before any code is generated. Candidates are:
- Constant folding of parameter expressions, such as `2*pi/3 + pi/6`.
- Inlining of user-defined gates.
- Cancelling adjacent self-inverse gates (for example, two `h` in a row).
- Merging adjacent rotations on the same qubit.

The exact set of optimizations is not decided yet.

## Future Directions
Once semantic analysis and optimization are complete, the project will likely branch into one of two directions:
1. **Transpilation**: Translating OpenQASM 2.0 into Python code targeting IBM's Qiskit API.
2. **Simulation**: Simulating quantum circuit execution directly on classical computers.

## Showcase

QAssembler reads an OpenQASM 2.0 file and reports syntax errors with source locations, 
then prints the abstract syntax tree (AST) it built. Run it with `main <file>`.

**Input** (`Template.qasm`)

```qasm
OPENQASM 2.0;
include "qelib1.inc";

// comment

qreg q[3];
qreg ancilla[1];
creg c[3];
creg flag[1];

gate cp(theta) control, target {
    u1(theta/2) control;
    cx control, target;
    u1(-theta/2) target;
    cx control, target;
    u1(theta/2) target;
}

gate qft3 q0, q1, q2 {
    h q0;
    cp(pi/2) q1, q0;
    cp(pi/4) q2, q0;
    
    h q1;
    cp(pi/2) q2, q1;
    
    h q2;
    
    cx q0, q2;
    cx q2, q0;
    cx q0, q2;
}

h q[0];
cx q[0], q[1];
cx q[1], q[2];

reset ancilla[0];
h ancilla[0];
cx ancilla[0], q[2];

opaque custom_rot(theta, phi) q;

barrier q[0], q[1], q[2], ancilla[0];

qft3 q[0], q[1], q[2];

rz(2*pi/3 + pi/6) q[0];
rx(pi/4) q[1];

barrier q[0], q[1], q[2], ancilla[0];

measure ancilla[0] -> flag[0];

if (flag == 1) x q[0];
if (flag == 1) z q[2];

measure q[0] -> c[0];
measure q[1] -> c[1];
measure q[2] -> c[2];

```

**Output**

```text
----- SourceManager -----
File Template.qasm: 854 characters
----- TokenManager -----
OPENQASM
2.0
;
include
qelib1.inc
;
qreg
q
[
3
]
;
qreg
ancilla
[
1
]
;
creg
c
[
3
]
;

<...skip>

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
measure
q
[
2
]
->
c
[
2
]
;

----- ErrorManager -----
----- AST -----
#0    OpenQASM      tok=0 [OPENQASM]      left=1     right=npos  Version=2.0
#1    Include       tok=3 [include]       left=4     right=npos  
#2    QregDecl      tok=6 [qreg]          left=7     right=3     
#3    QregDecl      tok=12 [qreg]         left=13    right=1     
#4    CregDecl      tok=18 [creg]         left=19    right=3     
#5    CregDecl      tok=24 [creg]         left=25    right=1     
#6    TwoIdentList  tok=32 [(]            left=0     right=1     
#7    GateHeader    tok=31 [cp]           left=31    right=6     
#8    Ident         tok=41 [theta]        left=npos  right=npos  
#9    Number        tok=43 [2]            left=npos  right=npos  
#10   Div           tok=42 [/]            left=8     right=9     
#11   ExprList      tok=40 [(]            left=2     right=npos  
#12   QregRef       tok=45 [control]      left=45    right=npos  
#13   QregRefList   tok=45 [control]      left=3     right=npos  Childs=[12]
#14   GateCall      tok=39 [u1]           left=11    right=13    
#15   ExprList      tok=48 [control]      left=4     right=npos  
#16   QregRef       tok=48 [control]      left=48    right=npos  
#17   QregRef       tok=50 [target]       left=50    right=npos  
#18   QregRefList   tok=48 [control]      left=5     right=npos  Childs=[16, 17]
#19   GateCall      tok=47 [cx]           left=15    right=18    
#20   Ident         tok=55 [theta]        left=npos  right=npos  
#21   Neg           tok=54 [-]            left=20    right=npos  
#22   Number        tok=57 [2]            left=npos  right=npos  
#23   Div           tok=56 [/]            left=21    right=22    
#24   ExprList      tok=53 [(]            left=6     right=npos  
#25   QregRef       tok=59 [target]       left=59    right=npos  
#26   QregRefList   tok=59 [target]       left=7     right=npos  Childs=[25]
#27   GateCall      tok=52 [u1]           left=24    right=26    
#28   ExprList      tok=62 [control]      left=8     right=npos  
#29   QregRef       tok=62 [control]      left=62    right=npos  
#30   QregRef       tok=64 [target]       left=64    right=npos  
#31   QregRefList   tok=62 [control]      left=9     right=npos  Childs=[29, 30]
#32   GateCall      tok=61 [cx]           left=28    right=31    
#33   Ident         tok=68 [theta]        left=npos  right=npos  
#34   Number        tok=70 [2]            left=npos  right=npos  
#35   Div           tok=69 [/]            left=33    right=34    
#36   ExprList      tok=67 [(]            left=10    right=npos  
#37   QregRef       tok=72 [target]       left=72    right=npos  
#38   QregRefList   tok=72 [target]       left=11    right=npos  Childs=[37]
#39   GateCall      tok=66 [u1]           left=36    right=38    
#40   GateBody      tok=38 [{]            left=12    right=npos  
#41   GateDecl      tok=30 [gate]         left=7     right=40    
#42   TwoIdentList  tok=77 [q0]           left=13    right=14    
#43   GateHeader    tok=76 [qft3]         left=76    right=42    
#44   ExprList      tok=84 [q0]           left=15    right=npos  
#45   QregRef       tok=84 [q0]           left=84    right=npos  
#46   QregRefList   tok=84 [q0]           left=16    right=npos  Childs=[45]
#47   GateCall      tok=83 [h]            left=44    right=46    
#48   Pi            tok=88 [pi]           left=npos  right=npos  
#49   Number        tok=90 [2]            left=npos  right=npos  
#50   Div           tok=89 [/]            left=48    right=49    
#51   ExprList      tok=87 [(]            left=17    right=npos  
#52   QregRef       tok=92 [q1]           left=92    right=npos  
#53   QregRef       tok=94 [q0]           left=94    right=npos  
#54   QregRefList   tok=92 [q1]           left=18    right=npos  Childs=[52, 53]
#55   GateCall      tok=86 [cp]           left=51    right=54    
#56   Pi            tok=98 [pi]           left=npos  right=npos  
#57   Number        tok=100 [4]           left=npos  right=npos  
#58   Div           tok=99 [/]            left=56    right=57    
#59   ExprList      tok=97 [(]            left=19    right=npos  
#60   QregRef       tok=102 [q2]          left=102   right=npos  
#61   QregRef       tok=104 [q0]          left=104   right=npos  
#62   QregRefList   tok=102 [q2]          left=20    right=npos  Childs=[60, 61]
#63   GateCall      tok=96 [cp]           left=59    right=62    
#64   ExprList      tok=107 [q1]          left=21    right=npos  
#65   QregRef       tok=107 [q1]          left=107   right=npos  
#66   QregRefList   tok=107 [q1]          left=22    right=npos  Childs=[65]
#67   GateCall      tok=106 [h]           left=64    right=66    
#68   Pi            tok=111 [pi]          left=npos  right=npos  
#69   Number        tok=113 [2]           left=npos  right=npos  
#70   Div           tok=112 [/]           left=68    right=69    
#71   ExprList      tok=110 [(]           left=23    right=npos  
#72   QregRef       tok=115 [q2]          left=115   right=npos  
#73   QregRef       tok=117 [q1]          left=117   right=npos  
#74   QregRefList   tok=115 [q2]          left=24    right=npos  Childs=[72, 73]
#75   GateCall      tok=109 [cp]          left=71    right=74    
#76   ExprList      tok=120 [q2]          left=25    right=npos  
#77   QregRef       tok=120 [q2]          left=120   right=npos  
#78   QregRefList   tok=120 [q2]          left=26    right=npos  Childs=[77]
#79   GateCall      tok=119 [h]           left=76    right=78    
#80   ExprList      tok=123 [q0]          left=27    right=npos  
#81   QregRef       tok=123 [q0]          left=123   right=npos  
#82   QregRef       tok=125 [q2]          left=125   right=npos  
#83   QregRefList   tok=123 [q0]          left=28    right=npos  Childs=[81, 82]
#84   GateCall      tok=122 [cx]          left=80    right=83    
#85   ExprList      tok=128 [q2]          left=29    right=npos  
#86   QregRef       tok=128 [q2]          left=128   right=npos  
#87   QregRef       tok=130 [q0]          left=130   right=npos  
#88   QregRefList   tok=128 [q2]          left=30    right=npos  Childs=[86, 87]
#89   GateCall      tok=127 [cx]          left=85    right=88    
#90   ExprList      tok=133 [q0]          left=31    right=npos  
#91   QregRef       tok=133 [q0]          left=133   right=npos  
#92   QregRef       tok=135 [q2]          left=135   right=npos  
#93   QregRefList   tok=133 [q0]          left=32    right=npos  Childs=[91, 92]
#94   GateCall      tok=132 [cx]          left=90    right=93    
#95   GateBody      tok=82 [{]            left=33    right=npos  
#96   GateDecl      tok=75 [gate]         left=43    right=95    
#97   ExprList      tok=139 [q]           left=34    right=npos  
#98   QregRef       tok=139 [q]           left=139   right=141   
#99   QregRefList   tok=139 [q]           left=35    right=npos  Childs=[98]
#100  GateCall      tok=138 [h]           left=97    right=99    
#101  ExprList      tok=145 [q]           left=36    right=npos  
#102  QregRef       tok=145 [q]           left=145   right=147   
#103  QregRef       tok=150 [q]           left=150   right=152   
#104  QregRefList   tok=145 [q]           left=37    right=npos  Childs=[102, 103]
#105  GateCall      tok=144 [cx]          left=101   right=104   
#106  ExprList      tok=156 [q]           left=38    right=npos  
#107  QregRef       tok=156 [q]           left=156   right=158   
#108  QregRef       tok=161 [q]           left=161   right=163   
#109  QregRefList   tok=156 [q]           left=39    right=npos  Childs=[107, 108]
#110  GateCall      tok=155 [cx]          left=106   right=109   
#111  QregRef       tok=167 [ancilla]     left=167   right=169   
#112  Reset         tok=166 [reset]       left=111   right=npos  
#113  ExprList      tok=173 [ancilla]     left=40    right=npos  
#114  QregRef       tok=173 [ancilla]     left=173   right=175   
#115  QregRefList   tok=173 [ancilla]     left=41    right=npos  Childs=[114]
#116  GateCall      tok=172 [h]           left=113   right=115   
#117  ExprList      tok=179 [ancilla]     left=42    right=npos  
#118  QregRef       tok=179 [ancilla]     left=179   right=181   
#119  QregRef       tok=184 [q]           left=184   right=186   
#120  QregRefList   tok=179 [ancilla]     left=43    right=npos  Childs=[118, 119]
#121  GateCall      tok=178 [cx]          left=117   right=120   
#122  TwoIdentList  tok=191 [(]           left=44    right=45    
#123  GateHeader    tok=190 [custom_rot]  left=190   right=122   
#124  Opaque        tok=189 [opaque]      left=123   right=npos  
#125  QregRef       tok=199 [q]           left=199   right=201   
#126  QregRef       tok=204 [q]           left=204   right=206   
#127  QregRef       tok=209 [q]           left=209   right=211   
#128  QregRef       tok=214 [ancilla]     left=214   right=216   
#129  QregRefList   tok=199 [q]           left=46    right=npos  Childs=[125, 126, 127, 128]
#130  Barrier       tok=198 [barrier]     left=129   right=npos  
#131  ExprList      tok=220 [q]           left=47    right=npos  
#132  QregRef       tok=220 [q]           left=220   right=222   
#133  QregRef       tok=225 [q]           left=225   right=227   
#134  QregRef       tok=230 [q]           left=230   right=232   
#135  QregRefList   tok=220 [q]           left=48    right=npos  Childs=[132, 133, 134]
#136  GateCall      tok=219 [qft3]        left=131   right=135   
#137  Number        tok=237 [2]           left=npos  right=npos  
#138  Pi            tok=239 [pi]          left=npos  right=npos  
#139  Mul           tok=238 [*]           left=137   right=138   
#140  Number        tok=241 [3]           left=npos  right=npos  
#141  Div           tok=240 [/]           left=139   right=140   
#142  Pi            tok=243 [pi]          left=npos  right=npos  
#143  Number        tok=245 [6]           left=npos  right=npos  
#144  Div           tok=244 [/]           left=142   right=143   
#145  Add           tok=242 [+]           left=141   right=144   
#146  ExprList      tok=236 [(]           left=49    right=npos  
#147  QregRef       tok=247 [q]           left=247   right=249   
#148  QregRefList   tok=247 [q]           left=50    right=npos  Childs=[147]
#149  GateCall      tok=235 [rz]          left=146   right=148   
#150  Pi            tok=254 [pi]          left=npos  right=npos  
#151  Number        tok=256 [4]           left=npos  right=npos  
#152  Div           tok=255 [/]           left=150   right=151   
#153  ExprList      tok=253 [(]           left=51    right=npos  
#154  QregRef       tok=258 [q]           left=258   right=260   
#155  QregRefList   tok=258 [q]           left=52    right=npos  Childs=[154]
#156  GateCall      tok=252 [rx]          left=153   right=155   
#157  QregRef       tok=264 [q]           left=264   right=266   
#158  QregRef       tok=269 [q]           left=269   right=271   
#159  QregRef       tok=274 [q]           left=274   right=276   
#160  QregRef       tok=279 [ancilla]     left=279   right=281   
#161  QregRefList   tok=264 [q]           left=53    right=npos  Childs=[157, 158, 159, 160]
#162  Barrier       tok=263 [barrier]     left=161   right=npos  
#163  QregRef       tok=285 [ancilla]     left=285   right=287   
#164  CregRef       tok=290 [flag]        left=290   right=292   
#165  Measure       tok=284 [measure]     left=163   right=164   
#166  Condition     tok=297 [flag]        left=297   right=299   
#167  ExprList      tok=302 [q]           left=54    right=npos  
#168  QregRef       tok=302 [q]           left=302   right=304   
#169  QregRefList   tok=302 [q]           left=55    right=npos  Childs=[168]
#170  GateCall      tok=301 [x]           left=167   right=169   
#171  If            tok=295 [if]          left=166   right=170   
#172  Condition     tok=309 [flag]        left=309   right=311   
#173  ExprList      tok=314 [q]           left=56    right=npos  
#174  QregRef       tok=314 [q]           left=314   right=316   
#175  QregRefList   tok=314 [q]           left=57    right=npos  Childs=[174]
#176  GateCall      tok=313 [z]           left=173   right=175   
#177  If            tok=307 [if]          left=172   right=176   
#178  QregRef       tok=320 [q]           left=320   right=322   
#179  CregRef       tok=325 [c]           left=325   right=327   
#180  Measure       tok=319 [measure]     left=178   right=179   
#181  QregRef       tok=331 [q]           left=331   right=333   
#182  CregRef       tok=336 [c]           left=336   right=338   
#183  Measure       tok=330 [measure]     left=181   right=182   
#184  QregRef       tok=342 [q]           left=342   right=344   
#185  CregRef       tok=347 [c]           left=347   right=349   
#186  Measure       tok=341 [measure]     left=184   right=185   
#187  Program       tok=0 [OPENQASM]      left=58    right=npos  Childs=[0, 1, 2, 3, 4, 5, 41, 96, 100, 105, 110, 112, 116, 121, 124, 130, 136, 149, 156, 162, 165, 171, 177, 180, 183, 186]

extras:
  $0  = [33]
  $1  = [35, 37]
  $2  = [10]
  $3  = [12]
  $4  = []
  $5  = [16, 17]
  $6  = [23]
  $7  = [25]
  $8  = []
  $9  = [29, 30]
  $10 = [35]
  $11 = [37]
  $12 = [14, 19, 27, 32, 39]
  $13 = []
  $14 = [77, 79, 81]
  $15 = []
  $16 = [45]
  $17 = [50]
  $18 = [52, 53]
  $19 = [58]
  $20 = [60, 61]
  $21 = []
  $22 = [65]
  $23 = [70]
  $24 = [72, 73]
  $25 = []
  $26 = [77]
  $27 = []
  $28 = [81, 82]
  $29 = []
  $30 = [86, 87]
  $31 = []
  $32 = [91, 92]
  $33 = [47, 55, 63, 67, 75, 79, 84, 89, 94]
  $34 = []
  $35 = [98]
  $36 = []
  $37 = [102, 103]
  $38 = []
  $39 = [107, 108]
  $40 = []
  $41 = [114]
  $42 = []
  $43 = [118, 119]
  $44 = [192, 194]
  $45 = [196]
  $46 = [125, 126, 127, 128]
  $47 = []
  $48 = [132, 133, 134]
  $49 = [145]
  $50 = [147]
  $51 = [152]
  $52 = [154]
  $53 = [157, 158, 159, 160]
  $54 = []
  $55 = [168]
  $56 = []
  $57 = [174]
  $58 = [0, 1, 2, 3, 4, 5, 41, 96, 100, 105, 110, 112, 116, 121, 124, 130, 136, 149, 156, 162, 165, 171, 177, 180, 183, 186]

----- AST tree -----
Program  #187
  OpenQASM 2.0  #0
  Include "qelib1.inc"  #1
  QregDecl q[3]  #2
  QregDecl ancilla[1]  #3
  CregDecl c[3]  #4
  CregDecl flag[1]  #5
  GateDecl  #41
    GateHeader cp  #7
    GateBody  #40
      GateCall u1  #14
        ExprList  #11
          Div  #10
            Ident theta  #8
            Number 2  #9
        QregRefList  #13
          QregRef control  #12
      GateCall cx  #19
        ExprList  #15
        QregRefList  #18
          QregRef control  #16
          QregRef target  #17
      GateCall u1  #27
        ExprList  #24
          Div  #23
            Neg  #21
              Ident theta  #20
            Number 2  #22
        QregRefList  #26
          QregRef target  #25
      GateCall cx  #32
        ExprList  #28
        QregRefList  #31
          QregRef control  #29
          QregRef target  #30
      GateCall u1  #39
        ExprList  #36
          Div  #35
            Ident theta  #33
            Number 2  #34
        QregRefList  #38
          QregRef target  #37
  GateDecl  #96
    GateHeader qft3  #43
    GateBody  #95
      GateCall h  #47
        ExprList  #44
        QregRefList  #46
          QregRef q0  #45
      GateCall cp  #55
        ExprList  #51
          Div  #50
            Pi  #48
            Number 2  #49
        QregRefList  #54
          QregRef q1  #52
          QregRef q0  #53
      GateCall cp  #63
        ExprList  #59
          Div  #58
            Pi  #56
            Number 4  #57
        QregRefList  #62
          QregRef q2  #60
          QregRef q0  #61
      GateCall h  #67
        ExprList  #64
        QregRefList  #66
          QregRef q1  #65
      GateCall cp  #75
        ExprList  #71
          Div  #70
            Pi  #68
            Number 2  #69
        QregRefList  #74
          QregRef q2  #72
          QregRef q1  #73
      GateCall h  #79
        ExprList  #76
        QregRefList  #78
          QregRef q2  #77
      GateCall cx  #84
        ExprList  #80
        QregRefList  #83
          QregRef q0  #81
          QregRef q2  #82
      GateCall cx  #89
        ExprList  #85
        QregRefList  #88
          QregRef q2  #86
          QregRef q0  #87
      GateCall cx  #94
        ExprList  #90
        QregRefList  #93
          QregRef q0  #91
          QregRef q2  #92
  GateCall h  #100
    ExprList  #97
    QregRefList  #99
      QregRef q[0]  #98
  GateCall cx  #105
    ExprList  #101
    QregRefList  #104
      QregRef q[0]  #102
      QregRef q[1]  #103
  GateCall cx  #110
    ExprList  #106
    QregRefList  #109
      QregRef q[1]  #107
      QregRef q[2]  #108
  Reset  #112
    QregRef ancilla[0]  #111
  GateCall h  #116
    ExprList  #113
    QregRefList  #115
      QregRef ancilla[0]  #114
  GateCall cx  #121
    ExprList  #117
    QregRefList  #120
      QregRef ancilla[0]  #118
      QregRef q[2]  #119
  Opaque  #124
    GateHeader custom_rot  #123
  Barrier  #130
    QregRefList  #129
      QregRef q[0]  #125
      QregRef q[1]  #126
      QregRef q[2]  #127
      QregRef ancilla[0]  #128
  GateCall qft3  #136
    ExprList  #131
    QregRefList  #135
      QregRef q[0]  #132
      QregRef q[1]  #133
      QregRef q[2]  #134
  GateCall rz  #149
    ExprList  #146
      Add  #145
        Div  #141
          Mul  #139
            Number 2  #137
            Pi  #138
          Number 3  #140
        Div  #144
          Pi  #142
          Number 6  #143
    QregRefList  #148
      QregRef q[0]  #147
  GateCall rx  #156
    ExprList  #153
      Div  #152
        Pi  #150
        Number 4  #151
    QregRefList  #155
      QregRef q[1]  #154
  Barrier  #162
    QregRefList  #161
      QregRef q[0]  #157
      QregRef q[1]  #158
      QregRef q[2]  #159
      QregRef ancilla[0]  #160
  Measure  #165
    QregRef ancilla[0]  #163
    CregRef flag[0]  #164
  If  #171
    Condition flag == 1  #166
    GateCall x  #170
      ExprList  #167
      QregRefList  #169
        QregRef q[0]  #168
  If  #177
    Condition flag == 1  #172
    GateCall z  #176
      ExprList  #173
      QregRefList  #175
        QregRef q[2]  #174
  Measure  #180
    QregRef q[0]  #178
    CregRef c[0]  #179
  Measure  #183
    QregRef q[1]  #181
    CregRef c[1]  #182
  Measure  #186
    QregRef q[2]  #184
    CregRef c[2]  #185
```
d