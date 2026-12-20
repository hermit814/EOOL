from dol_c_kit import Project, assemble_lis, assemble_ori, write_lis, write_ori

def sign_extend(value, bits):
    sign_bit = 1 << (bits - 1)
    return (value & (sign_bit - 1)) - (value & sign_bit)

def patch_osarena_low(dol, _rom_end):
    stack_size = 0x10000
    db_stack_size = 0x2000
    
    # Stacks are 8 byte aligned
    _stack_addr = (_rom_end + stack_size + 7 + 0x100) & 0xFFFFFFF8
    _stack_end = _stack_addr - stack_size
    _db_stack_addr = (_stack_addr + db_stack_size + 7 + 0x100) & 0xFFFFFFF8
    _db_stack_end = _db_stack_addr - db_stack_size
    
    # OSArena is 32 byte aligned
    _osarena_lo = (_stack_addr + 31) & 0xFFFFFFE0
    _db_osarena_lo = (_db_stack_addr + 31) & 0xFFFFFFE0
    
    
    if p.verbose == True:
        print("")
        print("What's new:")
        print("_rom_end: {0}".format(hex(_rom_end)))
        print("_stack_end: {0}".format(hex(_stack_end)))
        print("_stack_addr: {0}".format(hex(_stack_addr)))
        print("_osarena_lo: {0}".format(hex(_osarena_lo)))
        print("_db_stack_end: {0}".format(hex(_db_stack_end)))
        print("_db_stack_addr: {0}".format(hex(_db_stack_addr)))
        print("_db_osarena_lo: {0}".format(hex(_db_osarena_lo)))
    
    
    # It can be assumed that the _db_stack_addr value is also set somewhere.
    # However, it does not seem to matter, as the DBStack is not allocated.
    
    # In [OSInit]...
    # OSSetArenaLo( _db_osarena_lo );
    dol.seek(0x80237998)
    write_lis( dol, 3,    sign_extend( _db_osarena_lo >> 16   , 16 ) )
    write_ori( dol, 3, 3,              _db_osarena_lo & 0xFFFF       )
    

p = Project(base_addr=0x803E0000)
#p = Project(verbose=True)
p.set_osarena_patcher(patch_osarena_low)
p.add_gecko_txt_file("gecko_patches_md.txt")
p.c_flags.append("-ffixed-r30")
p.c_flags.append("-ffixed-r31")
p.c_flags.append("-Wno-implicit-function-declaration")
p.c_flags.append("-Wno-int-conversion")
p.c_flags.append("-Wno-incompatible-pointer-types")
p.c_flags.append("-Wno-implicit-int")
p.c_flags.append("-Wno-return-mismatch")
p.c_flags.append("-Wno-declaration-missing-parameter-type")

p.build_dol("ratsgc_md.dol", "main.dol")
    
p.save_map("code_md.map")
