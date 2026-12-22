// skydive-fix - lets OpenAI Skydive use the normal hardware video encoder on an
// AMD card, where macOS refuses its low-latency request with -12902.
//
// Only this: in the memory of running Skydive processes (signed
// com.openai.sky.dive, Team ID 2DC432GLL2), VideoToolbox and VideoProcessing
// ignore EnableLowLatencyRateControl (two 2-byte jumps). Nothing on disk is
// changed, no kext, no EFI, no login item; quitting Skydive undoes it.
//
// Built on VCNEncodeFix's "llrc" client half by DrogaBox (MIT, see LICENSE);
// its other features are compiled out of reach: this file has its own main.
#define main vcnencodefix_main
#include "vcnencodefix.c"
#undef main

// Parts of VCNEncodeFix this tool never uses.
int efi_command(const char* a, const char* b) { (void)a; (void)b; return 1; }
const cf_chip* cf_chip_for(uint32_t d) { (void)d; return NULL; }
uint32_t cf_floor_for(uint32_t d) { (void)d; return 0; }
uint32_t cf_vclk_mhz(uint32_t f) { (void)f; return 0; }
uint32_t cf_dclk_mhz(uint32_t f) { (void)f; return 0; }
bool cf_thermal_ok(int32_t a, int32_t b) { (void)a; (void)b; return false; }
void cf_close(cf_session* s) { (void)s; }
cf_status cf_read_temp(cf_session* s, int32_t* o) { (void)s; (void)o; return (cf_status)1; }
cf_status cf_acquire(cf_session* s, uint32_t f, uint32_t c, int32_t m, cf_pm_result* r) {
  (void)s; (void)f; (void)c; (void)m; (void)r; return (cf_status)1; }
cf_status cf_release(cf_session* s) { (void)s; return (cf_status)1; }
int cf_start_watcher(uint32_t c, cf_open_fn f, void* x, int* n) {
  (void)c; (void)f; (void)x; (void)n; return -1; }
int cf_watcher_done(int p, int n) { (void)p; (void)n; return 0; }
cf_status cf_open_iokit(cf_session** o, char* w, size_t n) {
  (void)o; (void)w; (void)n; return (cf_status)1; }

static int sd_check(void) {
  char os[128];
  os_line(os, sizeof(os));
  printf("系统：%s\n", os);
  bool found = gLlrc.available, access = !sip_blocks_access();
  if (found)
    printf("[通过] 要改的位置都核对上了（%s）\n", gLlrc.build->macos);
  else
    printf("[不行] 这个系统版本对不上，不会做任何修改：%s\n", gLlrc.reason);
  if (access)
    printf("[通过] 系统允许修改正在运行的程序\n");
  else
    printf("[不行] 系统保护（SIP 的调试限制）开着，macOS 会拒绝修改\n");
  int n = 0;
  pid_t* p = list_llrc_clients(&n);
  printf("Skydive：%s\n", n ? "正在运行" : "没有运行");
  for (int i = 0; i < n; i++) {
    char name[64];
    printf("  进程 %d（%s）\n", p[i], proc_short(p[i], name, sizeof(name)));
  }
  free(p);
  printf("结论：%s\n", found && access ? "可以用" : "先不要用");
  return found ? (access ? 0 : 4) : 3;
}

static int sd_run(void) {
  if (geteuid() != 0) {
    printf("需要用 sudo 运行\n");
    return 1;
  }
  if (!gLlrc.available || sip_blocks_access()) return sd_check();
  signal(SIGTERM, on_signal);
  signal(SIGINT, on_signal);
  signal(SIGHUP, on_signal);
  logf_("已开启，正在等 Skydive");
  for (unsigned t = 1; !gStop; t++) {
    gTick = t;
    for (int k = 0; k < kMaxClient; k++)  // forget processes that quit
      if (gClient[k].pid && start_time(gClient[k].pid) != gClient[k].start)
        gClient[k].pid = 0;
    int n = 0;
    pid_t* p = list_llrc_clients(&n);
    for (int i = 0; i < n; i++) consider_client(p[i]);
    free(p);
    retry_clients(t);
    usleep(100000);
  }
  logf_("已停止。已经打开的 Skydive 要退出后才会还原");
  return 0;
}

int main(int argc, char** argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  gLlrc.clientOnly = true;
  setup_llrc(true, "skydive");
  if (argc == 2 && !strcmp(argv[1], "check")) return sd_check();
  if (argc == 2 && !strcmp(argv[1], "run")) return sd_run();
  fprintf(stderr, "用法：skydive-fix check | run\n");
  return 2;
}
