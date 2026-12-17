import pefile,capstone
p=pefile.PE(r'C:\Users\Administrator\Desktop\aaaa\spreadfix.asi');md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
for sec in p.sections:
 if not sec.Characteristics&0x20000000:continue
 ins=list(md.disasm(sec.get_data(),p.OPTIONAL_HEADER.ImageBase+sec.VirtualAddress))
 for i,v in enumerate(ins):
  if any(x in v.op_str.lower() for x in ['0x73','0x74','0xb6','0xc8','0x52','0x53']):
   print('\n'.join(f'{a.address:08x} {a.mnemonic} {a.op_str}' for a in ins[max(0,i-3):i+5]));print()
