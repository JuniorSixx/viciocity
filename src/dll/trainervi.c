// Vicio City - parte "de dentro do jogo" (trainervi.dll, versao 2). Autor: JuniorSixx.
// GTA VI Scarlett 1.0.2.1 rodando no VODKA. Modo historia, uso pessoal.
// - acha o modulo do jogo, resolve as natives pelos stubs (.pdata), instala gancho no update de scripts
// - a cada quadro le comandos da memoria compartilhada "Local\TrainerVI_shm" e chama as natives no thread do jogo
// - cada chamada ao jogo passa por guard_call: se a funcao do jogo der erro, volta sem derrubar o jogo
// - se uma versao anterior ja estiver no jogo, troca o destino do gancho para esta versao (sem reiniciar o jogo)
#include <windows.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifndef MY_VERSION
#define MY_VERSION 2
#endif

// ---------------- log ----------------
static void logf_(const char* fmt, ...) {
  char path[MAX_PATH]; GetTempPathA(MAX_PATH, path); strcat(path, "trainervi.log");
  FILE* f = fopen(path, "a"); if (!f) return;
  SYSTEMTIME t; GetLocalTime(&t);
  fprintf(f, "[%02d:%02d:%02d.%03d] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
  va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
  fputc('\n', f); fclose(f);
}

// ---------------- memoria compartilhada (layout igual ao VicioCity.cs) ----------------
enum {
  T_GOD, T_FASTRUN, T_SUPERJUMP, T_INFAMMO, T_NOWANTED, T_STAMINA, T_VEHGOD, T_INVISIBLE,
  T_NORAGDOLL, T_SEATBELT, T_VEHPOWER, T_FREEZECLOCK, T_SLOWMO, T_LOWGRAV, T_NOGRAVCAR, T_POLICEBLIND, T_COUNT = 16
};
enum {
  C_HEAL_ALL, C_WANTED_UP, C_WANTED_DOWN, C_FILL_AMMO, C_REPAIR, C_GIVE_WEAPONS, C_LAUNCH, C_TELEPORT_WP,
  C_VEH_BOOST, C_VEH_FLIP, C_TIME_MORNING, C_TIME_NOON, C_TIME_EVENING, C_TIME_NIGHT, C_WEATHER_SUN, C_WEATHER_RAIN,
  C_WEATHER_FOG, C_WEATHER_RESET, C_CLEAN, C_VEH_STOP, C_FORWARD, C_WARP_LAST, C_DEBUG = 31, C_COUNT = 32
};
typedef struct {
  volatile LONG magic, version, ready, handlers, heartbeat;
  volatile LONG toggles[T_COUNT];
  volatile LONG cmds[C_COUNT];
  float run_mult, jump_power;
  volatile LONG ped_ok, wanted, in_vehicle, faults;
  char status[160];
} Shm;
static Shm* g_shm;

static void set_status(const char* s) { if (g_shm) { strncpy(g_shm->status, s, sizeof(g_shm->status) - 1); } logf_("status: %s", s); }

// ---------------- jogo ----------------
#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE  0x0B06D000u
static uintptr_t g_base, g_text, g_text_end;

#define READ_BITS (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)
static uintptr_t g_rd_lo, g_rd_hi;
static int readable(uintptr_t a, size_t n) {
  if (a >= g_rd_lo && a + n <= g_rd_hi) return 1;
  MEMORY_BASIC_INFORMATION m;
  if (VirtualQuery((void*)a, &m, sizeof m) != sizeof m) return 0;
  if (m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(m.Protect & READ_BITS)) return 0;
  g_rd_lo = (uintptr_t)m.BaseAddress; g_rd_hi = g_rd_lo + m.RegionSize;
  if (a + n <= g_rd_hi) return 1;
  return readable(g_rd_hi, a + n - g_rd_hi);
}

static uintptr_t find_game_image(void) {
  MEMORY_BASIC_INFORMATION m; uintptr_t a = 0;
  while (VirtualQuery((void*)a, &m, sizeof m) == sizeof m) {
    uintptr_t b = (uintptr_t)m.BaseAddress, s = m.RegionSize;
    if (m.State == MEM_COMMIT && !(m.Protect & PAGE_GUARD) && !(m.Protect & PAGE_NOACCESS) && (m.Protect & READ_BITS) && s >= 0x1000) {
      IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)b;
      if (d->e_magic == IMAGE_DOS_SIGNATURE && d->e_lfanew > 0 && d->e_lfanew < 0x3C0) {
        IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(b + d->e_lfanew);
        if (nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.TimeDateStamp == GAME_STAMP && nt->OptionalHeader.SizeOfImage == GAME_SIZE) return b;
      }
    }
    if (!s) break; a = b + s;
  }
  return 0;
}

// ---------------- chamada protegida ----------------
// guard_call(fn, arg): chama fn(arg). Se der excecao dentro, o tratador volta para guard_resume com eax=1.
uintptr_t g_guard_rsp;
static volatile DWORD g_guard_tid;
static volatile LONG g_guard_active;
static volatile DWORD g_last_fault_code; static volatile uintptr_t g_last_fault_rip;
extern int guard_call(void* fn, void* arg);
extern void guard_resume(void);
__asm__(
  ".intel_syntax noprefix\n"
  ".text\n"
  ".globl guard_call\n"
  "guard_call:\n"
  "  push rbx\n  push rbp\n  push rdi\n  push rsi\n  push r12\n  push r13\n  push r14\n  push r15\n"
  "  sub rsp, 0xC8\n"
  "  movdqu [rsp+0x20], xmm6\n  movdqu [rsp+0x30], xmm7\n  movdqu [rsp+0x40], xmm8\n  movdqu [rsp+0x50], xmm9\n"
  "  movdqu [rsp+0x60], xmm10\n  movdqu [rsp+0x70], xmm11\n  movdqu [rsp+0x80], xmm12\n  movdqu [rsp+0x90], xmm13\n"
  "  movdqu [rsp+0xA0], xmm14\n  movdqu [rsp+0xB0], xmm15\n"
  "  mov [rip+g_guard_rsp], rsp\n"
  "  mov rax, rcx\n  mov rcx, rdx\n"
  "  call rax\n"
  "  xor eax, eax\n"
  ".globl guard_resume\n"
  "guard_resume:\n"
  "  movdqu xmm6, [rsp+0x20]\n  movdqu xmm7, [rsp+0x30]\n  movdqu xmm8, [rsp+0x40]\n  movdqu xmm9, [rsp+0x50]\n"
  "  movdqu xmm10, [rsp+0x60]\n  movdqu xmm11, [rsp+0x70]\n  movdqu xmm12, [rsp+0x80]\n  movdqu xmm13, [rsp+0x90]\n"
  "  movdqu xmm14, [rsp+0xA0]\n  movdqu xmm15, [rsp+0xB0]\n"
  "  add rsp, 0xC8\n"
  "  pop r15\n  pop r14\n  pop r13\n  pop r12\n  pop rsi\n  pop rdi\n  pop rbp\n  pop rbx\n"
  "  ret\n"
  ".att_syntax\n");

static volatile LONG g_av_logged;
static void log_unguarded(EXCEPTION_POINTERS* e) {
  if (InterlockedIncrement(&g_av_logged) > 40) return;
  uintptr_t rip = (uintptr_t)e->ContextRecord->Rip; char mod[MAX_PATH] = "?"; HMODULE m = 0;
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)rip, &m)) GetModuleFileNameA(m, mod, MAX_PATH);
  char* slash = strrchr(mod, '\\');
  uintptr_t rel = m ? rip - (uintptr_t)m : (rip >= g_base && rip < g_base + GAME_SIZE ? rip - g_base : rip);
  logf_("excecao 0x%08lX thread %lu rip %s+0x%llX acesso 0x%llX", (unsigned long)e->ExceptionRecord->ExceptionCode, GetCurrentThreadId(),
        m ? (slash ? slash + 1 : mod) : (rip >= g_base && rip < g_base + GAME_SIZE ? "jogo" : "?"), (unsigned long long)rel,
        (unsigned long long)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0));
}

static LONG CALLBACK fault_handler(EXCEPTION_POINTERS* e) {
  if (!g_guard_active || GetCurrentThreadId() != g_guard_tid) {
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || e->ExceptionRecord->ExceptionCode == EXCEPTION_ILLEGAL_INSTRUCTION) log_unguarded(e);
    return EXCEPTION_CONTINUE_SEARCH;
  }
  DWORD c = e->ExceptionRecord->ExceptionCode;
  if (c != EXCEPTION_ACCESS_VIOLATION && c != EXCEPTION_ILLEGAL_INSTRUCTION && c != EXCEPTION_INT_DIVIDE_BY_ZERO &&
      c != EXCEPTION_PRIV_INSTRUCTION && c != EXCEPTION_ARRAY_BOUNDS_EXCEEDED && c != EXCEPTION_DATATYPE_MISALIGNMENT) return EXCEPTION_CONTINUE_SEARCH;
  g_last_fault_code = c; g_last_fault_rip = (uintptr_t)e->ContextRecord->Rip;
  g_guard_active = 0;
  e->ContextRecord->Rsp = g_guard_rsp;
  e->ContextRecord->Rip = (DWORD64)(uintptr_t)&guard_resume;
  e->ContextRecord->Rax = 1;
  return EXCEPTION_CONTINUE_EXECUTION;
}

static int safe_call(void* fn, void* arg) {
  g_guard_tid = GetCurrentThreadId(); g_guard_active = 1;
  int r = guard_call(fn, arg);
  g_guard_active = 0;
  if (r) { if (g_shm) g_shm->faults++; logf_("ERRO protegido: codigo 0x%08lX em rva 0x%llX", (unsigned long)g_last_fault_code, (unsigned long long)(g_last_fault_rip - g_base)); }
  return !r;
}

// ---------------- natives ----------------
typedef struct { uint64_t lo, hi; } Guid;
typedef struct { float x, y, z, w; } V3;
typedef struct {
  uint64_t* args; void* ret; int32_t argc; uint32_t reserved; uint8_t valid; uint8_t pad[7];
  uint64_t slots[32]; uint64_t rets[4];
} Ctx;
typedef void (*Handler)(Ctx*);

#define NATIVES(X) \
  X(GET_PLAYER_PED, 0x2DFE46C8D8A0DAA1) X(SET_ENTITY_INVINCIBLE, 0x3BD903475A3C78C9) X(GET_ENTITY_PROOFS, 0x05EF7715930F2528) \
  X(SET_ENTITY_PROOFS, 0x9076F4470511F663) X(GET_ENTITY_CAN_BE_DMG, 0x0D0FFA028A20618C) X(SET_ENTITY_CAN_BE_DMG, 0x46F179E0F2F92ADD) \
  X(SET_PLAYER_WANTED, 0x88C97E5E37D82C5F) X(SET_MAX_WANTED, 0x11DC91E6D75B42D3) X(GET_PLAYER_WANTED, 0xF6740262543ACD06) \
  X(GET_ENTITY_HEALTH, 0x158C3F087DC97878) X(GET_ENTITY_MAX_HEALTH, 0x92E8F3C3EA28A89F) X(SET_ENTITY_HEALTH, 0x742054EA53D89812) \
  X(SET_PED_MOVE_RATE, 0x5AF5C62EF7A407F0) X(SET_INFINITE_AMMO, 0x494358BE0455E1F9) X(REF_INFINITE_AMMO, 0xB97496400434A90C) \
  X(REFILL_AMMO_CURRENT, 0x543FAA0BF5D54848) X(GET_PED_VITAL, 0x8A0D044446E8FB87) X(GET_PED_VITAL_MAX, 0x9B2B5774602469A3) \
  X(SET_PED_VITAL, 0xC3357AF4A6E5DEC9) X(SET_VEHICLE_FIXED, 0x562E51A9867EED7D) X(SET_ENTITY_VELOCITY, 0x91692E90E3664484) \
  X(GET_VEHICLE_PED_IS_IN, 0xE5D157829F6B52FE) X(DOES_ENTITY_EXIST, 0xD1F0E9882BD42914) X(RESTORE_PED_STAMINA, 0x76405DE098A97F2F) \
  X(GET_STAMINA, 0x76C5574A88A5E358) X(GET_MAX_STAMINA, 0x49EC11AA34BD501D) X(SET_PED_MAX_TIME_UNDERWATER, 0xD7261ADD945BD73A) \
  X(SET_VEHICLE_STRONG, 0x36077FC254CEAAEA) X(SET_VEHICLE_TYRES_CAN_BURST, 0xCAEF901A142F5B16) \
  X(SET_VEHICLE_CAN_BE_VIS_DAMAGED, 0x17EEABE3B407ECE5) X(GET_VEHICLE_BODY_HEALTH, 0x81CC3E91BDEEC47A) \
  X(SET_VEHICLE_ENGINE_HEALTH, 0x74B9AB107423A466) X(SET_VEHICLE_BODY_HEALTH, 0x0D73985FAA33551B) \
  X(SET_VEHICLE_PETROL_HEALTH, 0x1C4136B3954D6E71) X(SET_VEHICLE_UNDRIVEABLE, 0x8EC5D56B9177B454) \
  X(IS_VEHICLE_TYRE_BURST, 0x0522993D57192214) X(SET_VEHICLE_TYRE_FIXED, 0xE96DF8FD94B93678) \
  X(GET_ENTITY_COORDS, 0x6C660BB25792A0F9) X(SET_ENTITY_COORDS, 0x53E25C7ADC65CCAE) X(GET_ENTITY_FORWARD, 0xA44F6468DBED263F) \
  X(GET_ENTITY_SPEED, 0x5ACC207E04945AEF) X(TASK_JUMP, 0xFB1F984EF51BF79E) X(IS_WAYPOINT_ACTIVE, 0x3954A11BDFD4E440) \
  X(GET_WAYPOINT_COORDS, 0x3C0878C4D64CF2F8) X(SET_ENTITY_VISIBLE, 0x37B27ED0E86B4B03) X(SET_PED_CAN_RAGDOLL, 0xA95AB1D54ED7C88F) \
  X(SET_PED_KNOCK_OFF_VEH, 0xE4B883B7859ACA96) X(SET_VEHICLE_POWER_INCREASE, 0xAD41E5E73182066B) \
  X(SET_VEHICLE_FORWARD_SPEED, 0x60ED09180606D50B) X(SET_VEHICLE_ON_GROUND, 0xFE1F80AD8D9CCCDA) X(SET_CLOCK, 0x04D21127C5AD3A60) \
  X(PAUSE_CLOCK, 0x6D40C881B2E5A6F3) X(SET_TIME_SCALE, 0xAF7AB7A9697D509F) X(SET_WEATHER_TYPE, 0x01F6A4A5A6E8B0E5) \
  X(CLEAR_OVERRIDE_WEATHER, 0x9001C33C7F5C670E) X(CLEAR_WEATHER_PERSIST, 0xECE1B51627A201A3) X(SET_GRAVITY_LEVEL, 0x469B4D7149A5CD26) \
  X(SET_VEHICLE_GRAVITY, 0x588ADBCC60B33179) X(SET_PED_AMMO_BY_TYPE, 0xEE189281A02E1E0F) X(GIVE_WEAPON_COLLECTION, 0x338DA2FB7665FB50) \
  X(HAS_PED_GOT_WEAPON, 0x770BD74372134FD0) X(CLEAR_PED_BLOOD, 0x5A5BA7E8701DD98A) X(CLEAR_PED_WETNESS, 0x255BC181638DF889) \
  X(SET_VEHICLE_DIRT, 0x116EA2F58A73CB9F) X(GET_ENTITY_HEADING, 0x91D0AAF83DCF226A) X(GET_PLAYER_INDEX, 0x26A8372BB81C7A4F) \
  X(SET_POLICE_IGNORE_PLAYER, 0x3CDC5451252F7504) X(SET_PED_GRAVITY, 0x495269F5600BB849) X(SET_PED_INTO_VEHICLE, 0xEE3A097B6582F6EB)

#define X_ENUM(n, h) N_##n,
enum { NATIVES(X_ENUM) N_COUNT };
#define X_HASH(n, h) h##ull,
static const uint64_t k_hash[N_COUNT] = { NATIVES(X_HASH) };
#define X_NAME(n, h) #n,
static const char* k_name[N_COUNT] = { NATIVES(X_NAME) };
static Handler g_handlers[N_COUNT];
static int g_nfault[N_COUNT];

static int extract_stub_hash(const uint8_t* fn, uint32_t fsize, uint64_t* hash) {
  uint32_t scan = fsize < 64 ? fsize : 64;
  for (uint32_t i = 0; i + 10 < scan; ++i) {
    if (fn[i] != 0x83 || fn[i + 1] != 0x79 || fn[i + 2] != 0x10 || fn[i + 3] != 0x00) continue;
    uint32_t bend = scan < i + 16 ? scan : i + 16; const uint8_t* t = 0;
    for (uint32_t j = i + 4; j + 2 <= bend; ++j) {
      if (fn[j] == 0x78) { t = fn + j + 2 + (int8_t)fn[j + 1]; break; }
      if (j + 6 <= scan && fn[j] == 0x0F && fn[j + 1] == 0x88) { int32_t r; memcpy(&r, fn + j + 2, 4); t = fn + j + 6 + r; break; }
    }
    if (!t || (uintptr_t)t < g_text || (uintptr_t)t + 26 > g_text_end || !readable((uintptr_t)t, 26)) return 0;
    for (uint32_t j = 0; j < 16; ++j)
      if (t[j] == 0x48 && t[j + 1] >= 0xB8 && t[j + 1] <= 0xBF) { memcpy(hash, t + j + 2, 8); return *hash != 0; }
    return 0;
  }
  return 0;
}

static int resolve_handlers(void) {
  IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew);
  IMAGE_DATA_DIRECTORY ex = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
  if (!ex.VirtualAddress || ex.Size < sizeof(RUNTIME_FUNCTION)) return 0;
  RUNTIME_FUNCTION* f = (RUNTIME_FUNCTION*)(g_base + ex.VirtualAddress);
  size_t n = ex.Size / sizeof(RUNTIME_FUNCTION); int stubs = 0, found = 0;
  for (size_t i = 0; i < n; ++i) {
    if (f[i].EndAddress <= f[i].BeginAddress) continue;
    uintptr_t a = g_base + f[i].BeginAddress; uint32_t len = f[i].EndAddress - f[i].BeginAddress;
    if (a < g_text || a + len > g_text_end) continue;
    if (!readable(a, len < 64 ? len : 64)) continue;
    uint64_t h;
    if (extract_stub_hash((const uint8_t*)a, len, &h)) {
      stubs++;
      for (int k = 0; k < N_COUNT; ++k) if (k_hash[k] == h && !g_handlers[k]) { g_handlers[k] = (Handler)a; found++; }
    }
  }
  logf_("stubs de natives: %d, natives usadas resolvidas: %d/%d", stubs, found, N_COUNT);
  for (int k = 0; k < N_COUNT; ++k) if (!g_handlers[k]) logf_("  FALTANDO %s", k_name[k]);
  if (g_shm) g_shm->handlers = stubs;
  return stubs;
}

static Ctx g_ctx;
static void c_reset(void) { memset(&g_ctx, 0, sizeof g_ctx); g_ctx.args = g_ctx.slots; g_ctx.ret = g_ctx.rets; g_ctx.valid = 1; }
static void p_u64(uint64_t v) { if (g_ctx.argc < 32) g_ctx.slots[g_ctx.argc++] = v; }
static void p_i(int32_t v) { uint64_t s = 0; memcpy(&s, &v, 4); p_u64(s); }
static void p_u(uint32_t v) { p_u64(v); }
static void p_f(float v) { uint64_t s = 0; memcpy(&s, &v, 4); p_u64(s); }
static void p_b(int v) { p_u64(v ? 1 : 0); }
static void p_g(Guid g) { p_u64(g.lo); p_u64(g.hi); }
static void p_v3(V3 v) { uint64_t s[2]; v.w = 0; memcpy(s, &v, 16); p_u64(s[0]); p_u64(s[1]); }
// chama a native protegida; se der erro 3 vezes, ela e desligada
static char g_seen[N_COUNT];
static int c_call(int n) {
  Handler f = g_handlers[n]; if (!f) return 0;
  if (!g_seen[n]) logf_("1a chamada: %s (%d args)", k_name[n], g_ctx.argc);
  int ok = safe_call((void*)f, &g_ctx);
  if (!g_seen[n]) { g_seen[n] = 1; if (ok) logf_("   ok: %s", k_name[n]); }
  if (!ok) {
    logf_("  native com erro: %s", k_name[n]);
    if (++g_nfault[n] >= 3) { g_handlers[n] = 0; logf_("  %s desligada apos 3 erros", k_name[n]); }
    memset(g_ctx.rets, 0, sizeof g_ctx.rets); return 0;
  }
  return 1;
}
static int32_t r_i(void) { int32_t v; memcpy(&v, g_ctx.rets, 4); return v; }
static float r_f(void) { float v; memcpy(&v, g_ctx.rets, 4); return v; }
static int r_b(void) { return *(uint8_t*)g_ctx.rets != 0; }
static Guid r_g(void) { Guid g; memcpy(&g, g_ctx.rets, 16); return g; }
static V3 r_v3(void) { V3 v; memcpy(&v, g_ctx.rets, 16); return v; }
static int g_valid(Guid g) { return g.lo != 0 || g.hi != 0; }
static int guid_eq(Guid a, Guid b) { return a.lo == b.lo && a.hi == b.hi; }
static const Guid kNone = { 0, 0 };

static Guid N_PlayerPed(void) { c_reset(); p_i(0); return c_call(N_GET_PLAYER_PED) ? r_g() : kNone; }
static void N_SetInvincible(Guid e, int on) { c_reset(); p_g(e); p_b(on); c_call(N_SET_ENTITY_INVINCIBLE); }
static int32_t N_GetProofs(Guid e) { c_reset(); p_g(e); return c_call(N_GET_ENTITY_PROOFS) ? r_i() : 0; }
static void N_SetProofs(Guid e, int32_t p) { c_reset(); p_g(e); p_i(p); p_b(0); c_call(N_SET_ENTITY_PROOFS); }
static int N_GetCanBeDamaged(Guid e) { c_reset(); p_g(e); return c_call(N_GET_ENTITY_CAN_BE_DMG) ? r_b() : 1; }
static void N_SetCanBeDamaged(Guid e, int on) { c_reset(); p_g(e); p_b(on); c_call(N_SET_ENTITY_CAN_BE_DMG); }
static int32_t N_GetWanted(Guid p) { c_reset(); p_g(p); return c_call(N_GET_PLAYER_WANTED) ? r_i() : 0; }
static void N_SetWanted(Guid p, int32_t l) { c_reset(); p_g(p); p_i(l); c_call(N_SET_PLAYER_WANTED); }
static void N_SetMaxWanted(int32_t l) { c_reset(); p_i(l); c_call(N_SET_MAX_WANTED); }
static int32_t N_GetHealth(Guid e) { c_reset(); p_g(e); return c_call(N_GET_ENTITY_HEALTH) ? r_i() : 0; }
static int32_t N_GetMaxHealth(Guid e) { c_reset(); p_g(e); p_b(0); return c_call(N_GET_ENTITY_MAX_HEALTH) ? r_i() : 0; }
static void N_SetHealth(Guid e, int32_t v) { c_reset(); p_g(e); p_i(v); p_g(kNone); p_b(0); p_i(0); c_call(N_SET_ENTITY_HEALTH); }
static void N_MoveRate(Guid p, float m) { c_reset(); p_g(p); p_f(m); c_call(N_SET_PED_MOVE_RATE); }
static void N_InfAmmo(Guid p, int on) { c_reset(); p_g(p); p_b(on); c_call(N_SET_INFINITE_AMMO); c_reset(); p_g(p); p_b(on); c_call(N_REF_INFINITE_AMMO); }
static void N_RefillAmmo(Guid p) { c_reset(); p_g(p); c_call(N_REFILL_AMMO_CURRENT); }
static float N_Vital(Guid p, int i) { c_reset(); p_g(p); p_i(i); return c_call(N_GET_PED_VITAL) ? r_f() : -1; }
static float N_VitalMax(Guid p, int i) { c_reset(); p_g(p); p_i(i); return c_call(N_GET_PED_VITAL_MAX) ? r_f() : -1; }
static void N_SetVital(Guid p, int i, float v) { c_reset(); p_g(p); p_f(v); p_i(i); c_call(N_SET_PED_VITAL); }
static void N_RestoreVitals(Guid p) {
  for (int32_t i = 0; i < 6; ++i) { float m = N_VitalMax(p, i); if (isfinite(m) && m > 0.0f && N_Vital(p, i) < m) N_SetVital(p, i, m); }
}
static float N_Stamina(Guid p) { c_reset(); p_g(p); return c_call(N_GET_STAMINA) ? r_f() : -1; }
static float N_MaxStamina(Guid p) { c_reset(); p_g(p); return c_call(N_GET_MAX_STAMINA) ? r_f() : -1; }
static void N_RestoreStamina(Guid p) { float m = N_MaxStamina(p); if (!(m > 0 && m < 100000)) m = 100; c_reset(); p_g(p); p_f(m); c_call(N_RESTORE_PED_STAMINA); }
static void N_Velocity(Guid e, float x, float y, float z) { V3 v = { x, y, z, 0 }; c_reset(); p_g(e); p_v3(v); c_call(N_SET_ENTITY_VELOCITY); }
static Guid N_VehicleOf(Guid p) { c_reset(); p_g(p); p_b(0); return c_call(N_GET_VEHICLE_PED_IS_IN) ? r_g() : kNone; }
static int N_Exists(Guid e) { c_reset(); p_g(e); return c_call(N_DOES_ENTITY_EXIST) ? r_b() : 0; }
static V3 N_Coords(Guid e) { V3 z = { 0 }; c_reset(); p_g(e); p_b(1); return c_call(N_GET_ENTITY_COORDS) ? r_v3() : z; }
static void N_SetCoords(Guid e, V3 v) { c_reset(); p_g(e); p_v3(v); p_b(0); p_b(0); p_b(0); p_b(0); p_f(-1.0f); c_call(N_SET_ENTITY_COORDS); }
static V3 N_Forward(Guid e) { V3 z = { 0 }; c_reset(); p_g(e); return c_call(N_GET_ENTITY_FORWARD) ? r_v3() : z; }
static float N_Speed(Guid e) { c_reset(); p_g(e); return c_call(N_GET_ENTITY_SPEED) ? r_f() : 0; }
static void N_Bool(int n, Guid e, int on) { c_reset(); p_g(e); p_b(on); c_call(n); }
static void N_Float(int n, Guid e, float f) { c_reset(); p_g(e); p_f(f); c_call(n); }

static void N_RepairVehicle(Guid v) {
  c_reset(); p_g(v); c_call(N_SET_VEHICLE_FIXED);
  N_Float(N_SET_VEHICLE_ENGINE_HEALTH, v, 1.0f); N_Float(N_SET_VEHICLE_BODY_HEALTH, v, 1.0f); N_Float(N_SET_VEHICLE_PETROL_HEALTH, v, 1.0f);
  N_Bool(N_SET_VEHICLE_UNDRIVEABLE, v, 0);
  for (int t = 0; t < 8; ++t) {
    c_reset(); p_g(v); p_i(t); p_b(0);
    if (c_call(N_IS_VEHICLE_TYRE_BURST) && r_b()) { c_reset(); p_g(v); p_i(t); c_call(N_SET_VEHICLE_TYRE_FIXED); }
  }
  N_Float(N_SET_VEHICLE_DIRT, v, 0.0f);
}

static uint32_t joaat(const char* s) {
  uint32_t h = 0;
  for (; *s; ++s) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; h += (uint8_t)c; h += h << 10; h ^= h >> 6; }
  h += h << 3; h ^= h >> 11; h += h << 15; return h;
}
static void N_Weather(const char* name) {
  c_reset(); p_u(joaat(name)); p_b(1); p_b(1); p_b(0); p_f(0.0f); p_b(0); p_b(1); c_call(N_SET_WEATHER_TYPE);
}
static void N_Clock(int h, int m) { c_reset(); p_i(h); p_i(m); p_i(0); p_b(0); c_call(N_SET_CLOCK); }

static const uint32_t k_ammo[] = { 0x743D4F54u, 0x0D05319Fu, 0x6C7D23B8u, 0x90083D3Bu, 0x4C98087Bu, 0xF84B15C2u, 0x64356159u, 0x8328416Bu,
  0x57BD498Fu, 0x6AA1343Fu, 0x6D3194F3u, 0x2144350Eu, 0x5633F9D5u, 0x785B097Bu, 0x7BCB8955u, 0x7EE6CAA1u, 0x9AAA64ACu };
static const uint32_t k_weap[] = { 0x5595784F, 0x5875B5DC, 0x9C7767FE, 0x9F8BDBF9, 0x9B877501, 0x298D4E30, 0xEBA4BBDE, 0xD17E2826, 0x74FBF8D2, 0x0555971D };
static int count_weapons(Guid p) {
  int n = 0; for (size_t i = 0; i < sizeof k_weap / 4; ++i) { c_reset(); p_g(p); p_u(k_weap[i]); p_i(0); p_b(0); if (c_call(N_HAS_PED_GOT_WEAPON) && r_b()) n++; }
  return n;
}

// cheats embutidos do jogo (tabela base+0x63B6D10): funcoes void(void)
static void builtin_cheat(int idx) {
  void** table = (void**)(g_base + 0x63B6D10);
  void* f = table[idx];
  if ((uintptr_t)f < g_text || (uintptr_t)f >= g_text_end) { logf_("cheat embutido %d invalido", idx); return; }
  if (!safe_call(f, 0)) logf_("cheat embutido %d deu erro", idx);
}

// ---------------- logica por quadro ----------------
static LONG g_last_cmd[C_COUNT];
static int g_prev[T_COUNT];
static Guid g_god_ped, g_veh_god;
static int32_t g_base_proofs; static int g_base_dmg = 1;
static DWORD g_t_slow, g_t_wanted, g_t_ammo, g_t_veh, g_t_world, g_tp_protect_until;
static int g_space_prev, g_jump_frames;
static DWORD g_frame;
static int g_dbg_frames; static Guid g_dbg_ent; static float g_dbg_z0;
static int g_test_mode, g_test_frames;
static int g_lift_frames, g_lift_total; static float g_lift_height, g_lift_fwd; static Guid g_lift_ent;

static void god_apply(Guid ped) {
  g_base_proofs = N_GetProofs(ped); g_base_dmg = N_GetCanBeDamaged(ped);
  N_SetProofs(ped, 0xFF); N_SetCanBeDamaged(ped, 0); N_SetInvincible(ped, 1); g_god_ped = ped;
  logf_("invencibilidade ligada (proofs originais %d, dano %d)", g_base_proofs, g_base_dmg);
}
static void god_restore(void) {
  if (!g_valid(g_god_ped)) return;
  N_SetProofs(g_god_ped, g_base_proofs); N_SetCanBeDamaged(g_god_ped, g_base_dmg); N_SetInvincible(g_god_ped, 0);
  g_god_ped = kNone; logf_("invencibilidade desligada");
}
static void veh_god(Guid v, int on) {
  N_Bool(N_SET_ENTITY_INVINCIBLE, v, on);
  N_Bool(N_SET_ENTITY_CAN_BE_DMG, v, !on);
  N_SetProofs(v, on ? 0xFF : 0);
  N_Bool(N_SET_VEHICLE_STRONG, v, on);
  N_Bool(N_SET_VEHICLE_TYRES_CAN_BURST, v, !on);
  N_Bool(N_SET_VEHICLE_CAN_BE_VIS_DAMAGED, v, !on);
}

static void debug_dump(Guid ped, Guid veh, int inveh) {
  V3 c = N_Coords(ped);
  logf_("DEBUG pos %.2f %.2f %.2f  vel %.2f  vida %d/%d  procurado %d  carro %d", c.x, c.y, c.z, N_Speed(ped), N_GetHealth(ped), N_GetMaxHealth(ped), N_GetWanted(ped), inveh);
  logf_("DEBUG stamina %.2f/%.2f", N_Stamina(ped), N_MaxStamina(ped));
  for (int i = 0; i < 6; ++i) logf_("DEBUG vital[%d] = %.2f / %.2f", i, N_Vital(ped, i), N_VitalMax(ped, i));
  logf_("DEBUG armas conhecidas que o jogador tem: %d", count_weapons(ped));
  c_reset(); if (c_call(N_IS_WAYPOINT_ACTIVE)) logf_("DEBUG waypoint ativo: %d", r_b());
  if (inveh) { c_reset(); p_g(veh); if (c_call(N_GET_VEHICLE_BODY_HEALTH)) logf_("DEBUG carro lataria %.3f", r_f()); }
  logf_("DEBUG falhas protegidas ate agora: %ld", g_shm->faults);
}

static void tick(void) {
  Shm* s = g_shm; if (!s) return;
  s->heartbeat++; g_frame++;
  DWORD now = GetTickCount();
  Guid ped = N_PlayerPed();
  s->ped_ok = g_valid(ped);
  if (!g_valid(ped)) return;
  int t[T_COUNT]; for (int i = 0; i < T_COUNT; ++i) t[i] = s->toggles[i] != 0;

  Guid veh = N_VehicleOf(ped); int inveh = g_valid(veh) && N_Exists(veh); s->in_vehicle = inveh;

  // invencibilidade (tambem protege por alguns segundos depois de um teleporte)
  int god = t[T_GOD] || now < g_tp_protect_until;
  if (god) {
    if (!g_valid(g_god_ped) || !guid_eq(ped, g_god_ped)) god_apply(ped);
    int32_t mx = N_GetMaxHealth(ped), cur = N_GetHealth(ped);
    if (mx > 0 && cur < mx) N_SetHealth(ped, mx);
  } else if (g_valid(g_god_ped)) god_restore();

  // correr rapido
  if (t[T_FASTRUN]) { float m = s->run_mult; if (!(m >= 0.2f && m <= 5.0f)) m = 2.0f; N_MoveRate(ped, m); }
  else if (g_prev[T_FASTRUN]) N_MoveRate(ped, 1.0f);

  // super pulo: Espaco a pe -> o personagem sobe por posicao durante alguns quadros (a velocidade
  // nao funciona no personagem neste jogo), levando o embalo para frente; depois cai sem tomar dano
  int space = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
  if (t[T_SUPERJUMP] && space && !g_space_prev && !inveh && g_lift_frames == 0) {
    float sp = N_Speed(ped); if (!(sp >= 0 && sp < 40)) sp = 0;
    g_lift_total = g_lift_frames = 20; g_lift_height = 11.0f; g_lift_fwd = sp > 1.5f ? 0.08f * sp : 0;
    g_lift_ent = ped; g_tp_protect_until = now + 6000;
  }
  g_space_prev = space;
  if (g_lift_frames > 0) {
    // subida com desaceleracao: quadro i sobe 2*(n-i)/n^2 da altura total
    int i = g_lift_total - g_lift_frames; g_lift_frames--;
    float n = (float)g_lift_total, dz = g_lift_height * 2.0f * (n - i) / (n * n);
    V3 p = N_Coords(g_lift_ent);
    if (isfinite(p.z)) {
      if (g_lift_fwd > 0) { V3 f = N_Forward(g_lift_ent); if (isfinite(f.x)) { p.x += f.x * g_lift_fwd; p.y += f.y * g_lift_fwd; } }
      p.z += dz; N_SetCoords(g_lift_ent, p);
    }
  }

  // municao infinita
  if (t[T_INFAMMO]) {
    if (!g_prev[T_INFAMMO] || now - g_t_ammo > 1000) { N_InfAmmo(ped, 1); g_t_ammo = now; }
    N_RefillAmmo(ped);
  } else if (g_prev[T_INFAMMO]) N_InfAmmo(ped, 0);

  // policia
  if (now - g_t_wanted > 300) {
    g_t_wanted = now;
    if (t[T_NOWANTED]) { N_SetMaxWanted(0); if (N_GetWanted(ped) > 0) N_SetWanted(ped, 0); }
    s->wanted = N_GetWanted(ped);
  }
  if (!t[T_NOWANTED] && g_prev[T_NOWANTED]) N_SetMaxWanted(5);

  // folego infinito
  if (t[T_STAMINA] && (g_frame & 7) == 0) { N_RestoreStamina(ped); c_reset(); p_g(ped); p_f(100000.0f); c_call(N_SET_PED_MAX_TIME_UNDERWATER); }

  // jogador: invisivel / sem cair / cinto
  if (t[T_INVISIBLE] != g_prev[T_INVISIBLE] || (t[T_INVISIBLE] && (g_frame & 63) == 0)) N_Bool(N_SET_ENTITY_VISIBLE, ped, !t[T_INVISIBLE]);
  if (t[T_NORAGDOLL] || g_prev[T_NORAGDOLL]) if (t[T_NORAGDOLL] != g_prev[T_NORAGDOLL] || (g_frame & 15) == 0) N_Bool(N_SET_PED_CAN_RAGDOLL, ped, !t[T_NORAGDOLL]);
  if (t[T_SEATBELT] != g_prev[T_SEATBELT] || (t[T_SEATBELT] && (g_frame & 63) == 0)) { c_reset(); p_g(ped); p_i(t[T_SEATBELT] ? 1 : 0); c_call(N_SET_PED_KNOCK_OFF_VEH); }

  // veiculo
  if (t[T_VEHGOD] && inveh) {
    if (!guid_eq(veh, g_veh_god) || now - g_t_veh > 750) {
      if (!guid_eq(veh, g_veh_god)) { if (g_valid(g_veh_god) && N_Exists(g_veh_god)) veh_god(g_veh_god, 0); logf_("carro indestrutivel aplicado"); }
      veh_god(veh, 1); g_veh_god = veh; g_t_veh = now;
      c_reset(); p_g(veh); if (c_call(N_GET_VEHICLE_BODY_HEALTH) && r_f() < 0.98f) N_RepairVehicle(veh);
    }
  } else if (g_valid(g_veh_god) && !t[T_VEHGOD]) {
    if (N_Exists(g_veh_god)) veh_god(g_veh_god, 0);
    g_veh_god = kNone;
  }
  if (inveh && t[T_VEHPOWER] && (g_frame & 31) == 0) N_Float(N_SET_VEHICLE_POWER_INCREASE, veh, 4.0f);
  if (inveh && !t[T_VEHPOWER] && g_prev[T_VEHPOWER]) N_Float(N_SET_VEHICLE_POWER_INCREASE, veh, 1.0f);
  if (inveh && (t[T_NOGRAVCAR] != g_prev[T_NOGRAVCAR] || (t[T_NOGRAVCAR] && (g_frame & 31) == 0))) N_Bool(N_SET_VEHICLE_GRAVITY, veh, !t[T_NOGRAVCAR]);

  // mundo
  // T_FREEZECLOCK desativado: PAUSE_CLOCK da erro e trava o jogo nesta versao
  if (t[T_SLOWMO]) { c_reset(); p_f(0.35f); c_call(N_SET_TIME_SCALE); }
  else if (g_prev[T_SLOWMO]) { c_reset(); p_f(1.0f); c_call(N_SET_TIME_SCALE); }
  // T_LOWGRAV desativado: SET_GRAVITY_LEVEL derruba a fisica do jogo nesta versao

  for (int i = 0; i < T_COUNT; ++i) g_prev[i] = t[i];

  if (g_test_frames > 0) {
    int f = 60 - g_test_frames; g_test_frames--;
    if (g_test_mode == 1 && f >= 3 && f < 20) N_Velocity(ped, 0, 0, 14.0f);
    if (g_test_mode == 2 && f < 16) { V3 p = N_Coords(ped); p.z += 0.55f; N_SetCoords(ped, p); }
    if (f % 6 == 0 || g_test_frames == 0) logf_("TESTE %d quadro %d altura %+.2f", g_test_mode, f, N_Coords(ped).z - g_dbg_z0);
  }
  // diagnostico de altura durante o "lancar"
  if (g_dbg_frames > 0) {
    if (--g_dbg_frames == 0) logf_("DEBUG altura depois de 1s: %.2f (antes %.2f)", N_Coords(g_dbg_ent).z, g_dbg_z0);
  }

  // comandos de uma vez
  for (int c = 0; c < C_COUNT; ++c) {
    LONG v = s->cmds[c]; if (v == g_last_cmd[c]) continue; g_last_cmd[c] = v;
    logf_("comando %d", c);
    switch (c) {
      case C_HEAL_ALL: {
        int32_t mx = N_GetMaxHealth(ped); if (mx > 0) N_SetHealth(ped, mx);
        N_RestoreVitals(ped); N_RestoreStamina(ped);
        N_Bool(N_CLEAR_PED_BLOOD, ped, 0); c_reset(); p_g(ped); c_call(N_CLEAR_PED_WETNESS);
        builtin_cheat(2);
        break;
      }
      case C_WANTED_UP: { int32_t w = N_GetWanted(ped); N_SetWanted(ped, w < 5 ? w + 1 : 5); break; }
      case C_WANTED_DOWN: { int32_t w = N_GetWanted(ped); N_SetWanted(ped, w > 0 ? w - 1 : 0); break; }
      case C_FILL_AMMO:
        for (size_t i = 0; i < sizeof k_ammo / 4; ++i) { c_reset(); p_g(ped); p_u(k_ammo[i]); p_i(9999); p_u(0); c_call(N_SET_PED_AMMO_BY_TYPE); }
        N_RefillAmmo(ped); break;
      case C_REPAIR: if (inveh) N_RepairVehicle(veh); break;
      case C_GIVE_WEAPONS: {
        int before = count_weapons(ped);
        c_reset(); p_g(ped); p_u(0x066532DDu); p_u(0x066532DDu); c_call(N_GIVE_WEAPON_COLLECTION);
        logf_("armas: antes %d, depois %d", before, count_weapons(ped));
        break;
      }
      case C_LAUNCH: {
        Guid e = inveh ? veh : ped; g_dbg_ent = e; g_dbg_z0 = N_Coords(e).z; g_dbg_frames = 60;
        if (inveh) N_Velocity(e, 0, 0, 25.0f);
        else { g_lift_total = g_lift_frames = 30; g_lift_height = 25.0f; g_lift_fwd = 0; g_lift_ent = ped; g_tp_protect_until = now + 9000; }
        break;
      }
      case C_TELEPORT_WP: {
        c_reset(); if (!c_call(N_IS_WAYPOINT_ACTIVE) || !r_b()) { logf_("teleporte: nenhum ponto marcado no mapa"); break; }
        c_reset(); if (!c_call(N_GET_WAYPOINT_COORDS)) break;
        V3 w = r_v3(); logf_("teleporte para %.1f %.1f %.1f", w.x, w.y, w.z);
        if (!(isfinite(w.x) && isfinite(w.y))) break;
        if (!(w.z > 1.0f && w.z < 2000.0f)) w.z = 250.0f;
        else w.z += 1.0f;
        N_SetCoords(inveh ? veh : ped, w);
        g_tp_protect_until = now + 20000;
        break;
      }
      case C_VEH_BOOST: if (inveh) { c_reset(); p_g(veh); p_f(70.0f); p_b(0); c_call(N_SET_VEHICLE_FORWARD_SPEED); } break;
      case C_VEH_STOP: if (inveh) { c_reset(); p_g(veh); p_f(0.0f); p_b(0); c_call(N_SET_VEHICLE_FORWARD_SPEED); } break;
      case C_VEH_FLIP: if (inveh) { c_reset(); p_g(veh); p_b(1); p_i(0); p_b(0); c_call(N_SET_VEHICLE_ON_GROUND); } break;
      case C_TIME_MORNING: N_Clock(8, 0); break;
      case C_TIME_NOON: N_Clock(13, 0); break;
      case C_TIME_EVENING: N_Clock(19, 0); break;
      case C_TIME_NIGHT: N_Clock(23, 30); break;
      case C_WEATHER_SUN: N_Weather("extrasunny"); break;
      case C_WEATHER_RAIN: N_Weather("rain"); break;
      case C_WEATHER_FOG: N_Weather("foggy"); break;
      case C_WEATHER_RESET: c_reset(); c_call(N_CLEAR_OVERRIDE_WEATHER); c_reset(); c_call(N_CLEAR_WEATHER_PERSIST); break;
      case C_CLEAN: N_Bool(N_CLEAR_PED_BLOOD, ped, 0); c_reset(); p_g(ped); c_call(N_CLEAR_PED_WETNESS); if (inveh) N_Float(N_SET_VEHICLE_DIRT, veh, 0.0f); break;
      case C_FORWARD: {
        Guid e = inveh ? veh : ped; V3 p = N_Coords(e), f = N_Forward(e);
        if (isfinite(f.x) && (f.x != 0 || f.y != 0)) { p.x += f.x * 8; p.y += f.y * 8; p.z += 0.5f; N_SetCoords(e, p); }
        break;
      }
      case C_WARP_LAST: {
        if (inveh) break;
        c_reset(); p_g(ped); p_b(1); Guid last = c_call(N_GET_VEHICLE_PED_IS_IN) ? r_g() : kNone;
        if (!g_valid(last) || !N_Exists(last)) { logf_("ultimo veiculo: nenhum"); break; }
        c_reset(); p_g(ped); p_g(last); p_i(-1); c_call(N_SET_PED_INTO_VEHICLE); logf_("colocado no ultimo veiculo");
        break;
      }
      case C_DEBUG: debug_dump(ped, veh, inveh); break;
      case 30: // teste A: pulo do jogo + empurrao no ar
        g_test_mode = 1; g_test_frames = 60; g_dbg_z0 = N_Coords(ped).z; c_reset(); p_g(ped); p_b(1); c_call(N_TASK_JUMP); break;
      case 29: // teste B: subida por posicao
        g_test_mode = 2; g_test_frames = 60; g_dbg_z0 = N_Coords(ped).z; break;
      default: break;
    }
  }
}

// ---------------- gancho no update de scripts ----------------
typedef void (*UpdateFn)(void*);
static UpdateFn g_orig;
static volatile LONG g_in_tick;

static volatile LONG g_hook_calls;
static void hooked_update(void* coll) {
  LONG n = InterlockedIncrement(&g_hook_calls);
  if (n <= 2) logf_("gancho: chamada %ld (thread %lu) antes do original", n, GetCurrentThreadId());
  g_orig(coll);
  if (n <= 2) logf_("gancho: original voltou");
  if (InterlockedCompareExchange(&g_in_tick, 1, 0) == 0) { tick(); g_in_tick = 0; }
  if (n <= 2) logf_("gancho: tick voltou");
}

static const uint8_t k_update_bytes[19] = { 0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28,0x48,0x8D,0xB1,0x10,0x07,0x00,0x00 };

static uintptr_t find_pattern(const uint8_t* pat, size_t n) {
  uintptr_t found = 0; int count = 0;
  for (uintptr_t a = g_text; a + n <= g_text_end; ++a) {
    if ((a & 0xFFF) == 0 || a == g_text) { if (!readable(a, n)) { a = (a | 0xFFF); continue; } }
    if (memcmp((void*)a, pat, n) == 0) { found = a; if (++count > 1) return 0; }
  }
  return found;
}

// procura o gancho da versao 1: "FF 25 00000000 <abs64>" + NOPs, seguido do resto da funcao
static uintptr_t find_old_hook(void) {
  // o resto da funcao original continua igual depois dos 19 bytes; usa os 12 bytes seguintes como assinatura
  // (lidos da propria trampolim nao da; entao procura o padrao do gancho seguido de 5 NOPs)
  for (uintptr_t a = g_text; a + 19 <= g_text_end; ++a) {
    if ((a & 0xFFF) == 0 || a == g_text) { if (!readable(a, 19)) { a = (a | 0xFFF); continue; } }
    const uint8_t* p = (const uint8_t*)a;
    if (p[0] != 0xFF || p[1] != 0x25 || p[2] || p[3] || p[4] || p[5]) continue;
    if (p[14] != 0x90 || p[15] != 0x90 || p[16] != 0x90 || p[17] != 0x90 || p[18] != 0x90) continue;
    uint64_t dst; memcpy(&dst, p + 6, 8);
    // o destino tem que estar fora do jogo (na nossa DLL antiga)
    if (dst >= g_base && dst < g_base + GAME_SIZE) continue;
    HMODULE m = 0;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(uintptr_t)dst, &m)) continue;
    char name[MAX_PATH]; GetModuleFileNameA(m, name, MAX_PATH);
    if (!strstr(name, "trainervi")) continue;
    return a;
  }
  return 0;
}

// abre todas as outras threads ANTES de pausar (nada de alocar memoria com o jogo pausado)
static HANDLE g_thr[4096]; static int g_nthr;
static void suspend_others(int suspend) {
  if (suspend) {
    g_nthr = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te; te.dwSize = sizeof te; DWORD me = GetCurrentThreadId(), pid = GetCurrentProcessId();
    if (Thread32First(snap, &te)) do {
      if (te.th32OwnerProcessID != pid || te.th32ThreadID == me || g_nthr >= 4096) continue;
      HANDLE h = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
      if (h) g_thr[g_nthr++] = h;
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
    for (int i = 0; i < g_nthr; ++i) SuspendThread(g_thr[i]);
  } else {
    for (int i = 0; i < g_nthr; ++i) { ResumeThread(g_thr[i]); CloseHandle(g_thr[i]); }
    g_nthr = 0;
  }
}

static uint8_t* make_trampoline(uintptr_t target) {
  uint8_t* tramp = (uint8_t*)VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  if (!tramp) return 0;
  memcpy(tramp, k_update_bytes, 19);
  uint8_t jback[14] = { 0xFF,0x25,0,0,0,0 }; uint64_t back = target + 19; memcpy(jback + 6, &back, 8);
  memcpy(tramp + 19, jback, 14);
  return tramp;
}

static int install_hook(uintptr_t target, int replace_old) {
  if (!replace_old && memcmp((void*)target, k_update_bytes, 19) != 0) { set_status("Gancho: bytes inesperados, abortado"); return 0; }
  uint8_t* tramp = make_trampoline(target); if (!tramp) return 0;
  g_orig = (UpdateFn)tramp;
  uint8_t patch[19]; memset(patch, 0x90, sizeof patch);
  patch[0] = 0xFF; patch[1] = 0x25; memset(patch + 2, 0, 4); uint64_t dst = (uint64_t)(uintptr_t)&hooked_update; memcpy(patch + 6, &dst, 8);
  // confere a instrucao antes de escrever: jmp [rip+0] -> hooked_update
  { int32_t disp; uint64_t d; memcpy(&disp, patch + 2, 4); memcpy(&d, patch + 6, 8);
    if (patch[0] != 0xFF || patch[1] != 0x25 || disp != 0 || d != (uint64_t)(uintptr_t)&hooked_update) { set_status("Gancho montado errado, abortado"); return 0; } }
  DWORD old; if (!VirtualProtect((void*)target, 19, PAGE_EXECUTE_READWRITE, &old)) return 0;
  suspend_others(1);
  memcpy((void*)target, patch, 19);
  suspend_others(0);
  VirtualProtect((void*)target, 19, old, &old);
  FlushInstructionCache(GetCurrentProcess(), (void*)target, 19);
  return 1;
}

static DWORD WINAPI init_thread(void* arg) {
  (void)arg;
  HANDLE map = CreateFileMappingA(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, sizeof(Shm), "Local\\TrainerVI_shm");
  if (!map) { logf_("sem memoria compartilhada"); return 0; }
  g_shm = (Shm*)MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shm));
  if (!g_shm) return 0;
  if (g_shm->ready && g_shm->version >= MY_VERSION) { logf_("versao %ld ja carregada, ignorando", g_shm->version); return 0; }
  int upgrading = g_shm->ready && g_shm->version < MY_VERSION;
  g_shm->ready = 0;
  g_shm->magic = 0x54564931; g_shm->run_mult = 2.0f; g_shm->jump_power = 16.0f;
  for (int i = 0; i < C_COUNT; ++i) g_last_cmd[i] = g_shm->cmds[i];
  set_status("Procurando o jogo...");

  for (int tries = 0; tries < 600 && !g_base; ++tries) { g_base = find_game_image(); if (!g_base) Sleep(500); }
  if (!g_base) { set_status("Jogo (Scarlett 1.0.2.1) nao encontrado"); return 0; }
  IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew);
  IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
    if (memcmp(sec[i].Name, ".text", 5) == 0) { g_text = g_base + sec[i].VirtualAddress; g_text_end = g_text + (sec[i].Misc.VirtualSize ? sec[i].Misc.VirtualSize : sec[i].SizeOfRawData); }
  logf_("---- versao %d: jogo em %p ----", MY_VERSION, (void*)g_base);
  if (!g_text) { set_status("Sem secao .text"); return 0; }

  AddVectoredExceptionHandler(1, fault_handler);
  if (resolve_handlers() < 1000) { set_status("Natives nao encontradas (versao diferente?)"); return 0; }
  if (!g_handlers[N_GET_PLAYER_PED]) { set_status("Native do jogador nao encontrada"); return 0; }

  uintptr_t upd = find_pattern(k_update_bytes, 19);
  int replace = 0;
  if (!upd) { upd = find_old_hook(); replace = upd != 0; }
  if (!upd) { set_status("Funcao de update de scripts nao encontrada"); return 0; }
  logf_("update de scripts em rva 0x%llX (%s)", (unsigned long long)(upd - g_base), replace ? "trocando a versao antiga" : "gancho novo");
  if (!install_hook(upd, replace)) { set_status("Falha ao instalar o gancho"); return 0; }
  g_shm->version = MY_VERSION;
  g_shm->ready = 1;
  set_status(upgrading ? "Atualizado: cheats ativos dentro do jogo" : "Pronto: cheats ativos dentro do jogo");
  return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r) {
  (void)r;
  if (reason == DLL_PROCESS_ATTACH) {
    DisableThreadLibraryCalls(h);
    logf_("---- trainervi carregada ----");
    HANDLE t = CreateThread(0, 0, init_thread, 0, 0, 0); if (t) CloseHandle(t);
  }
  return TRUE;
}



