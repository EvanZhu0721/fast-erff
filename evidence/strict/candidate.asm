
candidate.o:     file format pe-x86-64


Disassembly of section .text:

0000000000000000 <refine_tail>:
   0:	48 83 ec 18          	sub    rsp,0x18
   4:	c5 f8 11 34 24       	vmovups XMMWORD PTR [rsp],xmm6
   9:	c5 fd 10 35 c0 06 00 00 	vmovupd ymm6,YMMWORD PTR [rip+0x6c0]        # 6d1 <fast_erff+0x5f1>	d: IMAGE_REL_AMD64_REL32	.rdata
  11:	c5 fd 10 25 20 06 00 00 	vmovupd ymm4,YMMWORD PTR [rip+0x620]        # 639 <fast_erff+0x559>	15: IMAGE_REL_AMD64_REL32	.rdata
  19:	48 ba 00 00 00 00 00 00 00 80 	movabs rdx,0x8000000000000000
  23:	c5 fd 10 2d 60 06 00 00 	vmovupd ymm5,YMMWORD PTR [rip+0x660]        # 68b <fast_erff+0x5ab>	27: IMAGE_REL_AMD64_REL32	.rdata
  2b:	c5 f9 7e c0          	vmovd  eax,xmm0
  2f:	89 c1                	mov    ecx,eax
  31:	48 c1 e0 20          	shl    rax,0x20
  35:	81 e1 ff ff ff 7f    	and    ecx,0x7fffffff
  3b:	48 21 d0             	and    rax,rdx
  3e:	c5 f9 6e c9          	vmovd  xmm1,ecx
  42:	c5 f2 5a c9          	vcvtss2sd xmm1,xmm1,xmm1
  46:	c5 f3 5c 0d 00 06 00 00 	vsubsd xmm1,xmm1,QWORD PTR [rip+0x600]        # 64e <fast_erff+0x56e>	4a: IMAGE_REL_AMD64_REL32	.rdata
  4e:	c5 f3 59 d9          	vmulsd xmm3,xmm1,xmm1
  52:	c5 fb 12 c9          	vmovddup xmm1,xmm1
  56:	c4 e3 75 18 c9 01    	vinsertf128 ymm1,ymm1,xmm1,0x1
  5c:	c4 e2 f5 a8 25 40 06 00 00 	vfmadd213pd ymm4,ymm1,YMMWORD PTR [rip+0x640]        # 6a5 <fast_erff+0x5c5>	61: IMAGE_REL_AMD64_REL32	.rdata
  65:	c4 e2 f5 a8 2d 80 06 00 00 	vfmadd213pd ymm5,ymm1,YMMWORD PTR [rip+0x680]        # 6ee <fast_erff+0x60e>	6a: IMAGE_REL_AMD64_REL32	.rdata
  6e:	c4 e2 cd 98 0d a0 06 00 00 	vfmadd132pd ymm1,ymm6,YMMWORD PTR [rip+0x6a0]        # 717 <fast_erff+0x637>	73: IMAGE_REL_AMD64_REL32	.rdata
  77:	c5 e3 59 c3          	vmulsd xmm0,xmm3,xmm3
  7b:	c5 fb 59 d0          	vmulsd xmm2,xmm0,xmm0
  7f:	c5 fb 12 c0          	vmovddup xmm0,xmm0
  83:	c5 fb 12 d2          	vmovddup xmm2,xmm2
  87:	c4 e3 6d 18 d2 01    	vinsertf128 ymm2,ymm2,xmm2,0x1
  8d:	c4 e2 d5 98 ca       	vfmadd132pd ymm1,ymm5,ymm2
  92:	c4 e2 dd 98 ca       	vfmadd132pd ymm1,ymm4,ymm2
  97:	c5 f9 28 d1          	vmovapd xmm2,xmm1
  9b:	c4 e3 7d 19 c9 01    	vextractf128 xmm1,ymm1,0x1
  a1:	c4 e2 e9 98 c1       	vfmadd132pd xmm0,xmm2,xmm1
  a6:	c5 f9 15 c8          	vunpckhpd xmm1,xmm0,xmm0
  aa:	c4 e2 f9 99 d9       	vfmadd132sd xmm3,xmm0,xmm1
  af:	c5 fb 10 05 e0 06 00 00 	vmovsd xmm0,QWORD PTR [rip+0x6e0]        # 797 <fast_erff+0x6b7>	b3: IMAGE_REL_AMD64_REL32	.rdata
  b7:	c5 fb 5c c3          	vsubsd xmm0,xmm0,xmm3
  bb:	c4 e1 f9 7e c2       	vmovq  rdx,xmm0
  c0:	48 09 d0             	or     rax,rdx
  c3:	c4 e1 f9 6e f0       	vmovq  xmm6,rax
  c8:	c5 cb 5a c6          	vcvtsd2ss xmm0,xmm6,xmm6
  cc:	c5 f8 77             	vzeroupper
  cf:	c5 f8 10 34 24       	vmovups xmm6,XMMWORD PTR [rsp]
  d4:	48 83 c4 18          	add    rsp,0x18
  d8:	c3                   	ret
  d9:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]

00000000000000e0 <fast_erff>:
  e0:	c5 f9 7e c2          	vmovd  edx,xmm0
  e4:	c5 f8 28 d0          	vmovaps xmm2,xmm0
  e8:	89 d0                	mov    eax,edx
  ea:	25 ff ff ff 7f       	and    eax,0x7fffffff
  ef:	3d ff ff 7f 32       	cmp    eax,0x327fffff
  f4:	0f 86 ce 00 00 00    	jbe    1c8 <fast_erff+0xe8>
  fa:	3d ff ff 7f 40       	cmp    eax,0x407fffff
  ff:	76 37                	jbe    138 <fast_erff+0x58>
 101:	c5 fa 10 05 f0 06 00 00 	vmovss xmm0,DWORD PTR [rip+0x6f0]        # 7f9 <fast_erff+0x719>	105: IMAGE_REL_AMD64_REL32	.rdata
 109:	c5 fa 10 0d 00 07 00 00 	vmovss xmm1,DWORD PTR [rip+0x700]        # 811 <fast_erff+0x731>	10d: IMAGE_REL_AMD64_REL32	.rdata
 111:	c5 f0 55 c0          	vandnps xmm0,xmm1,xmm0
 115:	c5 f0 54 ca          	vandps xmm1,xmm1,xmm2
 119:	c5 f8 56 c1          	vorps  xmm0,xmm0,xmm1
 11d:	3d ff ff 7f 7f       	cmp    eax,0x7f7fffff
 122:	0f 86 b8 00 00 00    	jbe    1e0 <fast_erff+0x100>
 128:	3d 00 00 80 7f       	cmp    eax,0x7f800000
 12d:	74 04                	je     133 <fast_erff+0x53>
 12f:	c5 ea 58 c2          	vaddss xmm0,xmm2,xmm2
 133:	c3                   	ret
 134:	0f 1f 40 00          	nop    DWORD PTR [rax+0x0]
 138:	c5 fa 5a e0          	vcvtss2sd xmm4,xmm0,xmm0
 13c:	c5 db 59 cc          	vmulsd xmm1,xmm4,xmm4
 140:	c1 e8 14             	shr    eax,0x14
 143:	b9 00 00 00 00       	mov    ecx,0x0
 148:	2d f0 03 00 00       	sub    eax,0x3f0
 14d:	0f 42 c1             	cmovb  eax,ecx
 150:	48 8d 0d 00 00 00 00 	lea    rcx,[rip+0x0]        # 157 <fast_erff+0x77>	153: IMAGE_REL_AMD64_REL32	.rdata
 157:	48 c1 e0 06          	shl    rax,0x6
 15b:	c5 f3 59 c1          	vmulsd xmm0,xmm1,xmm1
 15f:	48 01 c8             	add    rax,rcx
 162:	c5 fb 12 c9          	vmovddup xmm1,xmm1
 166:	c5 f9 10 68 10       	vmovupd xmm5,XMMWORD PTR [rax+0x10]
 16b:	c5 f9 10 58 30       	vmovupd xmm3,XMMWORD PTR [rax+0x30]
 170:	c4 e2 f1 a8 28       	vfmadd213pd xmm5,xmm1,XMMWORD PTR [rax]
 175:	c4 e2 f1 a8 58 20    	vfmadd213pd xmm3,xmm1,XMMWORD PTR [rax+0x20]
 17b:	c5 fb 59 c8          	vmulsd xmm1,xmm0,xmm0
 17f:	c5 db 59 c0          	vmulsd xmm0,xmm4,xmm0
 183:	c5 fb 12 c9          	vmovddup xmm1,xmm1
 187:	c4 e2 d1 98 cb       	vfmadd132pd xmm1,xmm5,xmm3
 18c:	c5 f1 15 d9          	vunpckhpd xmm3,xmm1,xmm1
 190:	c5 f3 59 cc          	vmulsd xmm1,xmm1,xmm4
 194:	c4 e2 f1 99 c3       	vfmadd132sd xmm0,xmm1,xmm3
 199:	c4 e1 f9 7e c0       	vmovq  rax,xmm0
 19e:	05 00 80 00 00       	add    eax,0x8000
 1a3:	a9 00 00 ff 0f       	test   eax,0xfff0000
 1a8:	75 16                	jne    1c0 <fast_erff+0xe0>
 1aa:	81 e2 00 00 00 40    	and    edx,0x40000000
 1b0:	74 0e                	je     1c0 <fast_erff+0xe0>
 1b2:	c5 f8 28 c2          	vmovaps xmm0,xmm2
 1b6:	e9 45 fe ff ff       	jmp    0 <refine_tail>
 1bb:	0f 1f 44 00 00       	nop    DWORD PTR [rax+rax*1+0x0]
 1c0:	c5 fb 5a c0          	vcvtsd2ss xmm0,xmm0,xmm0
 1c4:	c3                   	ret
 1c5:	0f 1f 00             	nop    DWORD PTR [rax]
 1c8:	c5 fa 5a c0          	vcvtss2sd xmm0,xmm0,xmm0
 1cc:	c5 fb 59 05 e8 06 00 00 	vmulsd xmm0,xmm0,QWORD PTR [rip+0x6e8]        # 8bc <fast_erff+0x7dc>	1d0: IMAGE_REL_AMD64_REL32	.rdata
 1d4:	c5 fb 5a c0          	vcvtsd2ss xmm0,xmm0,xmm0
 1d8:	c3                   	ret
 1d9:	0f 1f 80 00 00 00 00 	nop    DWORD PTR [rax+0x0]
 1e0:	c4 e2 79 99 05 10 07 00 00 	vfmadd132ss xmm0,xmm0,DWORD PTR [rip+0x710]        # 8f9 <fast_erff+0x819>	1e5: IMAGE_REL_AMD64_REL32	.rdata
 1e9:	c3                   	ret
 1ea:	90                   	nop
 1eb:	90                   	nop
 1ec:	90                   	nop
 1ed:	90                   	nop
 1ee:	90                   	nop
 1ef:	90                   	nop
