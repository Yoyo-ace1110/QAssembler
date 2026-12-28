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

/*
Program  #187
  OpenQASM 2.0  #0
  Include "qelib1.inc"  #1
  QregDecl q[3]  #2
  QregDecl ancilla[1]  #3
  CregDecl c[3]  #4
  CregDecl flag[1]  #5
  GateDecl  #41
  GateDecl  #96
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
    Condition flag == flag  #166
    GateCall x  #170
      ExprList  #167
      QregRefList  #169
        QregRef q[0]  #168
  If  #177
    Condition flag == flag  #172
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
*/
