
coremath.o:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <cr_erff>:
   0:	48 83 ec 28          	sub    rsp,0x28
   4:	c5 f8 11 34 24       	vmovups XMMWORD PTR [rsp],xmm6
   9:	c5 f8 11 7c 24 10    	vmovups XMMWORD PTR [rsp+0x10],xmm7
   f:	c5 f8 54 15 00 0e 00 00 	vandps xmm2,xmm0,XMMWORD PTR [rip+0xe00]        # e17 <cr_erff+0xe17>	13: IMAGE_REL_AMD64_REL32	.rdata
  17:	c5 f9 7e d0          	vmovd  eax,xmm2
  1b:	3d 44 d4 7a 40       	cmp    eax,0x407ad444
  20:	0f 87 ba 00 00 00    	ja     e0 <cr_erff+0xe0>
  26:	c5 fa 5a d8          	vcvtss2sd xmm3,xmm0,xmm0
  2a:	3d ff ff df 3e       	cmp    eax,0x3edfffff
  2f:	0f 86 e3 00 00 00    	jbe    118 <cr_erff+0x118>
  35:	c5 ea 5a c2          	vcvtss2sd xmm0,xmm2,xmm2
  39:	c5 ea 59 15 80 0e 00 00 	vmulss xmm2,xmm2,DWORD PTR [rip+0xe80]        # ec1 <cr_erff+0xec1>	3d: IMAGE_REL_AMD64_REL32	.rdata
  41:	48 8d 15 00 00 00 00 	lea    rdx,[rip+0x0]        # 48 <cr_erff+0x48>	44: IMAGE_REL_AMD64_REL32	.rdata
  48:	c5 fb 59 0d 78 0e 00 00 	vmulsd xmm1,xmm0,QWORD PTR [rip+0xe78]        # ec8 <cr_erff+0xec8>	4c: IMAGE_REL_AMD64_REL32	.rdata
  50:	c5 fb 5c 05 88 0e 00 00 	vsubsd xmm0,xmm0,QWORD PTR [rip+0xe88]        # ee0 <cr_erff+0xee0>	54: IMAGE_REL_AMD64_REL32	.rdata
  58:	c4 e1 fa 2c c2       	vcvttss2si rax,xmm2
  5d:	c4 e3 71 0b c9 0b    	vroundsd xmm1,xmm1,xmm1,0xb
  63:	c4 e2 f9 9d 0d 90 0e 00 00 	vfnmadd132sd xmm1,xmm0,QWORD PTR [rip+0xe90]        # efc <cr_erff+0xefc>	68: IMAGE_REL_AMD64_REL32	.rdata
  6c:	83 e8 07             	sub    eax,0x7
  6f:	48 c1 e0 06          	shl    rax,0x6
  73:	c5 f3 59 d1          	vmulsd xmm2,xmm1,xmm1
  77:	48 01 d0             	add    rax,rdx
  7a:	c5 fb 10 70 08       	vmovsd xmm6,QWORD PTR [rax+0x8]
  7f:	c5 fb 10 60 18       	vmovsd xmm4,QWORD PTR [rax+0x18]
  84:	c4 e2 f1 a9 30       	vfmadd213sd xmm6,xmm1,QWORD PTR [rax]
  89:	c4 e2 f1 a9 60 10    	vfmadd213sd xmm4,xmm1,QWORD PTR [rax+0x10]
  8f:	c5 fb 10 68 28       	vmovsd xmm5,QWORD PTR [rax+0x28]
  94:	c5 fb 10 78 30       	vmovsd xmm7,QWORD PTR [rax+0x30]
  99:	c4 e2 f1 a9 68 20    	vfmadd213sd xmm5,xmm1,QWORD PTR [rax+0x20]
  9f:	c4 e2 c1 99 48 38    	vfmadd132sd xmm1,xmm7,QWORD PTR [rax+0x38]
  a5:	c5 eb 59 c2          	vmulsd xmm0,xmm2,xmm2
  a9:	c4 e2 c9 99 e2       	vfmadd132sd xmm4,xmm6,xmm2
  ae:	c4 e2 d1 99 d1       	vfmadd132sd xmm2,xmm5,xmm1
  b3:	c5 fa 7e 0d a0 0e 00 00 	vmovq  xmm1,QWORD PTR [rip+0xea0]        # f5b <cr_erff+0xf5b>	b7: IMAGE_REL_AMD64_REL32	.rdata
  bb:	c4 e2 d9 99 c2       	vfmadd132sd xmm0,xmm4,xmm2
  c0:	c5 f1 55 c0          	vandnpd xmm0,xmm1,xmm0
  c4:	c5 f1 54 cb          	vandpd xmm1,xmm1,xmm3
  c8:	c5 f9 56 c1          	vorpd  xmm0,xmm0,xmm1
  cc:	c5 fb 5a c0          	vcvtsd2ss xmm0,xmm0,xmm0
  d0:	c5 f8 10 34 24       	vmovups xmm6,XMMWORD PTR [rsp]
  d5:	c5 f8 10 7c 24 10    	vmovups xmm7,XMMWORD PTR [rsp+0x10]
  db:	48 83 c4 28          	add    rsp,0x28
  df:	c3                   	ret
  e0:	3d 00 00 80 7f       	cmp    eax,0x7f800000
  e5:	0f 87 9d 00 00 00    	ja     188 <cr_erff+0x188>
  eb:	c5 fa 10 0d 10 0e 00 00 	vmovss xmm1,DWORD PTR [rip+0xe10]        # f03 <cr_erff+0xf03>	ef: IMAGE_REL_AMD64_REL32	.rdata
  f3:	c5 fa 10 15 20 0e 00 00 	vmovss xmm2,DWORD PTR [rip+0xe20]        # f1b <cr_erff+0xf1b>	f7: IMAGE_REL_AMD64_REL32	.rdata
  fb:	c5 e8 55 c9          	vandnps xmm1,xmm2,xmm1
  ff:	c5 e8 54 d0          	vandps xmm2,xmm2,xmm0
 103:	c5 f0 56 c2          	vorps  xmm0,xmm1,xmm2
 107:	74 c7                	je     d0 <cr_erff+0xd0>
 109:	c4 e2 79 9d 05 30 0e 00 00 	vfnmadd132ss xmm0,xmm0,DWORD PTR [rip+0xe30]        # f42 <cr_erff+0xf42>	10e: IMAGE_REL_AMD64_REL32	.rdata
 112:	eb bc                	jmp    d0 <cr_erff+0xd0>
 114:	0f 1f 40 00          	nop    DWORD PTR [rax+0x0]
 118:	c5 e3 59 cb          	vmulsd xmm1,xmm3,xmm3
 11c:	c5 fb 10 3d 38 0e 00 00 	vmovsd xmm7,QWORD PTR [rip+0xe38]        # f5c <cr_erff+0xf5c>	120: IMAGE_REL_AMD64_REL32	.rdata
 124:	c5 fb 10 25 58 0e 00 00 	vmovsd xmm4,QWORD PTR [rip+0xe58]        # f84 <cr_erff+0xf84>	128: IMAGE_REL_AMD64_REL32	.rdata
 12c:	c4 e2 f1 a9 3d 40 0e 00 00 	vfmadd213sd xmm7,xmm1,QWORD PTR [rip+0xe40]        # f75 <cr_erff+0xf75>	131: IMAGE_REL_AMD64_REL32	.rdata
 135:	c5 fb 10 2d 48 0e 00 00 	vmovsd xmm5,QWORD PTR [rip+0xe48]        # f85 <cr_erff+0xf85>	139: IMAGE_REL_AMD64_REL32	.rdata
 13d:	c4 e2 f1 a9 25 60 0e 00 00 	vfmadd213sd xmm4,xmm1,QWORD PTR [rip+0xe60]        # fa6 <cr_erff+0xfa6>	142: IMAGE_REL_AMD64_REL32	.rdata
 146:	c4 e2 f1 a9 2d 50 0e 00 00 	vfmadd213sd xmm5,xmm1,QWORD PTR [rip+0xe50]        # f9f <cr_erff+0xf9f>	14b: IMAGE_REL_AMD64_REL32	.rdata
 14f:	c5 f3 59 d1          	vmulsd xmm2,xmm1,xmm1
 153:	c5 eb 59 c2          	vmulsd xmm0,xmm2,xmm2
 157:	c4 e2 c1 99 e2       	vfmadd132sd xmm4,xmm7,xmm2
 15c:	c5 fb 10 3d 70 0e 00 00 	vmovsd xmm7,QWORD PTR [rip+0xe70]        # fd4 <cr_erff+0xfd4>	160: IMAGE_REL_AMD64_REL32	.rdata
 164:	c4 e2 c1 99 0d 68 0e 00 00 	vfmadd132sd xmm1,xmm7,QWORD PTR [rip+0xe68]        # fd5 <cr_erff+0xfd5>	169: IMAGE_REL_AMD64_REL32	.rdata
 16d:	c4 e2 d1 99 d1       	vfmadd132sd xmm2,xmm5,xmm1
 172:	c4 e2 d9 99 c2       	vfmadd132sd xmm0,xmm4,xmm2
 177:	c5 fb 59 c3          	vmulsd xmm0,xmm0,xmm3
 17b:	c5 fb 5a c0          	vcvtsd2ss xmm0,xmm0,xmm0
 17f:	e9 4c ff ff ff       	jmp    d0 <cr_erff+0xd0>
 184:	0f 1f 40 00          	nop    DWORD PTR [rax+0x0]
 188:	c5 fa 58 c0          	vaddss xmm0,xmm0,xmm0
 18c:	e9 3f ff ff ff       	jmp    d0 <cr_erff+0xd0>
 191:	90                   	nop
 192:	90                   	nop
 193:	90                   	nop
 194:	90                   	nop
 195:	90                   	nop
 196:	90                   	nop
 197:	90                   	nop
 198:	90                   	nop
 199:	90                   	nop
 19a:	90                   	nop
 19b:	90                   	nop
 19c:	90                   	nop
 19d:	90                   	nop
 19e:	90                   	nop
 19f:	90                   	nop
