"""Run at the repository root with MSYS2 UCRT64 installed in C:/msys64."""
import os
import re
import subprocess
import sys
from datetime import datetime
from pathlib import Path

audit = Path(__file__).resolve().parent
root = audit.parent
mode = sys.argv[1] if len(sys.argv) >= 2 else ''
if not ((mode in ('original', 'final', 'stock') and len(sys.argv) == 2) or
        (mode == 'previous' and len(sys.argv) == 3)):
    sys.exit('Usage: python erff-audit/run.py original|final|stock, or previous <final-run-directory>')
tools = Path('C:/msys64/ucrt64/bin')
env = dict(os.environ, PATH=str(tools) + os.pathsep + os.environ['PATH'], OMP_NUM_THREADS='8')
flags = ['-O3', '-fno-fast-math', '-mfma']
strict = flags + ['-frounding-math']
compiler_flags = flags if mode=='stock' else strict
work = (Path(sys.argv[2]).resolve() if mode=='previous' else
        root/'build'/'erff-check'/(mode + '-' + datetime.now().strftime('%Y%m%d-%H%M%S-%f')))
artifacts = work/'build'
if mode != 'previous':
    artifacts.mkdir(parents=True)
print('Evidence:', work, flush=True)

def run(command, log, *, accept=(0,), priority=0):
    # MinGW's Windows linker cannot reopen a non-ASCII absolute output path.
    command = [str(command[0]), *(os.path.relpath(word, work) if isinstance(word, Path)
               and word.is_relative_to(root) else str(word) for word in command[1:])]
    with (work/'commands.txt').open('a', encoding='utf-8') as f:
        if priority:
            print(f'Windows process creation priority flag 0x{priority:x}', file=f)
        print(subprocess.list2cmdline(command), file=f)
    with (work/log).open('wb') as f:
        result = subprocess.run(command, cwd=work, env=env, stdout=f, stderr=subprocess.STDOUT,
                                creationflags=priority)
    if result.returncode not in accept:
        sys.exit(f'{log}: exit {result.returncode}; see {work/log}')
    return result.returncode

def build(compiler, args, name):
    run([tools/compiler, *args], name+'.build.log')

if mode=='previous':
    build('gcc.exe',[*strict,'-shared','original.c','-o',artifacts/'previous.dll'],'previous')
    build('g++.exe',[*strict,'-std=c++20',audit/'compare_previous.cpp','-o',
                     artifacts/'compare_previous.exe','-lmpfr','-lgmp'],'compare_previous')
    for index in range(1,4):
        log=f'previous-{index}.log'
        run([artifacts/'compare_previous.exe'],log,accept=(0,1),priority=subprocess.HIGH_PRIORITY_CLASS)
        print((work/log).read_text(),flush=True)
    sys.exit(0)

subprocess.run(['git','diff','--exit-code','erff-verifier-v1','--',
                'verify_erff.cpp','baseline/erff.c','build.ps1','erff-baseline.log'], cwd=root, check=True)
old = work/'original.c'
old.write_bytes(subprocess.check_output(['git','show','erff-initial:fast_erff.c'],cwd=root))
source = old if mode=='original' else root/'fast_erff.c'
for name, path in [('coremath',root/'baseline/erff.c'),('candidate',source)]:
    build('gcc.exe',[*compiler_flags,'-c',path,'-o',name+'.o'],name)
    build('gcc.exe',['-shared',name+'.o','-o',artifacts/(name+'.dll')],name+'-dll')
    run([tools/'objdump.exe','-drwC','-Mintel',name+'.o'],name+'.asm')
    run([tools/'objdump.exe','-h',name+'.o'],name+'.sections')
    run([tools/'nm.exe','-u',name+'.o'],name+'.undefined')
    if (work/(name+'.undefined')).stat().st_size:
        sys.exit(f'{name} has an unresolved call')
    # Compare executable code and constant pool directly under both flag sets.
    alternate_flags = strict if mode=='stock' else flags
    build('gcc.exe',[*alternate_flags,'-c',path,'-o',name+'-alternate.o'],name+'-alternate')
    for section in ('.text','.rdata'):
        for suffix in ('','-alternate'):
            obj=name+suffix
            run([tools/'objcopy.exe','--dump-section',section+'='+obj+section+'.bin',
                 obj+'.o',obj+'.copy.o'],obj+section+'.log')
        if (work/(name+section+'.bin')).read_bytes() != (work/(name+'-alternate'+section+'.bin')).read_bytes():
            sys.exit(f'{name}: stock and strict {section} differ')

build('g++.exe',[*compiler_flags,'-std=c++20',root/'verify_erff.cpp','-o',artifacts/'verify_erff.exe',
                 '-lmpfr','-lgmp'],'verify')
build('g++.exe',[*strict,'-std=c++20',audit/'pair.cpp','-o',artifacts/'pair.exe'],'pair')
build('gcc.exe',[*strict,'-fopenmp',audit/'flags.c','candidate.o','coremath.o','-o',artifacts/'flags.exe'],'flags')
verifier = artifacts/'verify_erff.exe'
for label in ('baseline','candidate'):
    run([verifier,label],label+'.log')
    print((work/(label+'.log')).read_text().splitlines()[-5:],flush=True)
run([artifacts/'pair.exe'],'pair.log')
print((work/'pair.log').read_text(),flush=True)
run([artifacts/'flags.exe','probe'],'flag-examples.log')
run([artifacts/'flags.exe','full'],'flags.log')
rows=re.findall(r'^result .+$',(work/'flags.log').read_text(),re.M)
for row in rows: print(row,flush=True)
if len(rows)!=4 or any('checked=4294967296' not in r or re.search(r'(?:diff|wrong)=[1-9]',r) for r in rows):
    sys.exit('Incomplete enumeration or an exception/return mismatch')
if mode in ('final','stock'):
    # Keep all pre-specified processes, including any failed rounds.
    outcomes=[]
    rounds = 6 if mode=='final' else 12
    for index in range(1,rounds+1):
        log=f'bench-{index}.log'
        outcomes.append(run([verifier,'bench'],log,accept=(0,1),priority=subprocess.HIGH_PRIORITY_CLASS))
        print(f'round {index} exit={outcomes[-1]}',flush=True)
    if any(outcomes): sys.exit('At least one round in the series did not pass')
