/* Writes the counters of a build made with SEEDLESS_PGO_GENERATE. */
int recon_profile_write(const char *path);

#ifdef SEEDLESS_PGO_GENERATE
void __llvm_profile_set_filename(const char *name);
int __llvm_profile_write_file(void);

int recon_profile_write(const char *path)
{
    static char name[1024];
    unsigned i = 0;
    while (path[i] && i + 1u < sizeof name) { name[i] = path[i]; i++; }
    name[i] = 0;
    __llvm_profile_set_filename(name);
    return __llvm_profile_write_file() == 0;
}
#else
int recon_profile_write(const char *path)
{
    (void)path;
    return 0;
}
#endif
