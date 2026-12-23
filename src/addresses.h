// Only relocation identifiers and non-cryptographic compatibility checks.
// No executable fragments or Address Library file are needed to compile.
inline P fingerprint(P where,size_t n=8){
 auto bytes=reinterpret_cast<const unsigned char*>(where);
 P result=14695981039346656037ULL;
 for(size_t i=0;i<n;++i)result=(result^bytes[i])*1099511628211ULL;
 return result;
}
struct Address {P id,rva,signature;};
constexpr Address addresses[]={
{2229734,0xc633e0,0xd69ec3ad6f593d8dULL},
{2222440,0xa37270,0x066d424af1c08876ULL},
{4797733,0x30f9fd0,0},
{2698073,0x32dd370,0},
{4796065,0x30e6e58,0},
{4796314,0x30e8930,0},
{4796297,0x30e88b0,0},
{2666307,0x2f4ba38,0},
{2666308,0x2f4ba3c,0},
{2189587,0x263440,0x32d09a030e0626fcULL},
{2193092,0x311b80,0x1e6139961f5ece6eULL},
{2201833,0x531490,0xb73ba0e6474b40e2ULL},
{2201886,0x533fa0,0xb73ba0e6474b40e2ULL},
{2201838,0x5318a0,0xb73ba0e6474b40e2ULL},
{2201809,0x530110,0xb73ba0e6474b40e2ULL},
{2268244,0x16688c0,0x1fb344d2e427a974ULL},
{2268263,0x166a620,0x1fb33cd2e4279bdcULL},
{2268265,0x166a7b0,0x1fb33cd2e4279bdcULL},
{2268272,0x166ad20,0xf44af3445cc1d0bcULL},
{2229968,0xc7bba0,0x8ca991965d2d279fULL},
{4471522,0x1e02a0,0x34e9eb030fcef851ULL},
{2267872,0x1657de0,0x1a45c9d9600f215fULL},
{2267874,0x1658240,0x155b7ad1413a01a6ULL},
{2268729,0x167dd20,0x4e1fea706eee8904ULL},
{2214545,0x8190f0,0x7452527c42134c43ULL},
{2230498,0xcb1550,0x07b6a0b23984249cULL},
{2209046,0x6cd730,0x1a45e1d9600f4a27ULL},
};
constexpr Address virtuals[]={
{0x256d2c0,0xd75170,0x1e6139961f5ece6eULL},
{0x256d458,0xcc93d0,0x5edd4a48d47182f0ULL},
{0x256d480,0xcc9b40,0x7b857fb06d285a10ULL},
{0x256d4f8,0xd7ec40,0x1e6139961f5ece6eULL},
{0x256d490,0xcc9ab0,0x1e6139961f5ece6eULL},
{0x256cd08,0xc7aa20,0x7c53186e6842b529ULL},
{0x256d128,0xd8a8e0,0x8806245b692123a1ULL},
{0x256d618,0xceb350,0xfa6d13fa4a5446cdULL},
{0x2568b70,0xc80680,0x37966a194c88ea77ULL},
};
