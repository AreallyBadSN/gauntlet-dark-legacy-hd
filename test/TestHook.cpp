#include "Core/TestHook.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <vector>
#include <sstream>

#include "Common/CommonTypes.h"
#include "Core/ActionReplay.h"
#include "Core/Core.h"
#include "Core/CoreTiming.h"
#include "Core/HW/Memmap.h"
#include "Core/PowerPC/JitInterface.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/State.h"
#include "Core/System.h"

namespace TestHook
{
bool g_pad_active = false;
GCPadStatus g_pads[4];

static int s_fd = -1;
static bool s_tried = false;
static long s_run = 0;
static u64 s_field = 0;
static std::atomic<int> s_pending{0};
static std::string s_arg;
static std::string s_buf;
static std::vector<std::pair<u32, u32>> s_watch;
static FILE* s_log = nullptr;
static bool s_reply_after_pending = false;

static void Send(const std::string& s)
{
  std::string t = s + "\n";
  size_t off = 0;
  while (off < t.size())
  {
    ssize_t n = ::write(s_fd, t.data() + off, t.size() - off);
    if (n <= 0)
      std::_Exit(3);
    off += n;
  }
}

static std::string ReadLine()
{
  while (true)
  {
    size_t p = s_buf.find('\n');
    if (p != std::string::npos)
    {
      std::string l = s_buf.substr(0, p);
      s_buf.erase(0, p + 1);
      return l;
    }
    char tmp[65536];
    ssize_t n = ::read(s_fd, tmp, sizeof(tmp));
    if (n <= 0)
      std::_Exit(0);
    s_buf.append(tmp, n);
  }
}

static void LogWatch(Core::System& system)
{
  if (!s_log)
    return;
  auto& mem = system.GetMemory();
  for (auto& [a, n] : s_watch)
    std::fwrite(mem.GetPointerForRange(a & 0x3fffffff, n), 1, n, s_log);
}

void OnField(Core::System& system)
{
  if (s_fd < 0)
  {
    if (s_tried)
      return;
    s_tried = true;
    const char* path = std::getenv("TESTHOOK_SOCK");
    if (!path)
      return;
    s_fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    sockaddr_un a{};
    a.sun_family = AF_UNIX;
    std::strncpy(a.sun_path, path, sizeof(a.sun_path) - 1);
    if (::connect(s_fd, reinterpret_cast<sockaddr*>(&a), sizeof(a)) != 0)
    {
      std::perror("testhook connect");
      s_fd = -1;
      return;
    }
  }
  s_field++;
  if (s_pending.load() != 0)
    return;
  if (s_reply_after_pending)
  {
    s_reply_after_pending = false;
    Send("ok");
  }
  else if (s_run > 0)
  {
    LogWatch(system);
    if (--s_run > 0)
      return;
    if (s_log)
      std::fflush(s_log);
    Send("ok");
  }
  auto& mem = system.GetMemory();
  while (true)
  {
    std::istringstream is(ReadLine());
    std::string c;
    is >> c;
    if (c == "run")
    {
      is >> s_run;
      return;
    }
    else if (c == "r")
    {
      u32 a, n;
      is >> std::hex >> a >> std::dec >> n;
      const u8* p = mem.GetPointerForRange(a & 0x3fffffff, n);
      std::string o;
      o.resize(n * 2);
      static const char* H = "0123456789abcdef";
      for (u32 i = 0; i < n; i++)
      {
        o[2 * i] = H[p[i] >> 4];
        o[2 * i + 1] = H[p[i] & 15];
      }
      Send(o);
    }
    else if (c == "w")
    {
      u32 a;
      std::string h;
      is >> std::hex >> a >> h;
      const u32 n = h.size() / 2;
      u8* p = mem.GetPointerForRange(a & 0x3fffffff, n);
      for (u32 i = 0; i < n; i++)
        p[i] = static_cast<u8>(std::stoul(h.substr(2 * i, 2), nullptr, 16));
      for (u32 x = a & ~31u; x < a + n; x += 32)
        system.GetPPCState().iCache.Invalidate(mem, system.GetJitInterface(), x);
      Send("ok");
    }
    else if (c == "pad")
    {
      int i, b, mx, my, cx, cy, l, r;
      is >> i >> b >> mx >> my >> cx >> cy >> l >> r;
      GCPadStatus s{};
      s.button = static_cast<u16>(b);
      s.stickX = mx;
      s.stickY = my;
      s.substickX = cx;
      s.substickY = cy;
      s.triggerLeft = l;
      s.triggerRight = r;
      s.analogA = (b & 0x100) ? 255 : 0;
      s.analogB = (b & 0x200) ? 255 : 0;
      s.isConnected = true;
      g_pads[i] = s;
      g_pad_active = true;
      Send("ok");
    }
    else if (c == "watch")
    {
      s_watch.clear();
      u32 a, n;
      while (is >> std::hex >> a >> std::dec >> n)
        s_watch.emplace_back(a, n);
      Send("ok");
    }
    else if (c == "log")
    {
      std::string f;
      is >> f;
      if (s_log)
        std::fclose(s_log);
      s_log = f.empty() ? nullptr : std::fopen(f.c_str(), "wb");
      Send("ok");
    }
    else if (c == "shot")
    {
      std::string f;
      is >> f;
      s_arg = f;
      s_pending = 3;
      s_reply_after_pending = true;
      return;
    }
    else if (c == "save" || c == "load")
    {
      std::string f;
      is >> f;
      s_arg = f;
      s_pending = c == "save" ? 1 : 2;
      s_reply_after_pending = true;
      return;
    }
    else if (c == "regs")
    {
      auto& ppc = system.GetPPCState();
      char buf[64];
      std::string o;
      std::snprintf(buf, sizeof(buf), "%08x %08x", ppc.pc, LR(ppc));
      o = buf;
      for (int i = 0; i < 32; i++)
      {
        std::snprintf(buf, sizeof(buf), " %08x", ppc.gpr[i]);
        o += buf;
      }
      Send(o);
    }
    else if (c == "ticks")
    {
      Send(std::to_string(system.GetCoreTiming().GetTicks()) + " " + std::to_string(s_field));
    }
    else if (c == "quit")
    {
      Send("ok");
      std::_Exit(0);
    }
    else
    {
      Send("err " + c);
    }
  }
}

void HostPoll(Core::System& system)
{
  const int p = s_pending.load();
  if (p == 0)
    return;
  if (p == 1)
    State::SaveAs(system, s_arg);
  else if (p == 2)
    State::LoadAs(system, s_arg);
  else if (p == 3)
    Core::SaveScreenShot(s_arg);
  s_pending = 0;
}
}  // namespace TestHook
