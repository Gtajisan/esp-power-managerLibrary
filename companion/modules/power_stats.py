"""
ESP-PowerManager-Pro — modules/power_stats.py
Developer: Farhan | ffjisan804@gmail.com
"""
import asyncio
from rich.table  import Table
from rich.panel  import Panel
from rich.text   import Text
from rich.prompt import Prompt
from rich        import box
import httpx

try:
    import plotext as plt
    HAS_PLOTEXT = True
except ImportError:
    HAS_PLOTEXT = False


class PowerStatsModule:
    def __init__(self, cfg: dict, console):
        self.cfg      = cfg
        self.console  = console
        self.base     = f"http://{cfg['esp_host']}:{cfg['esp_port']}"
        self.history  = []

    async def _fetch_power(self) -> dict:
        try:
            async with httpx.AsyncClient(timeout=self.cfg.get("timeout",6)) as c:
                r = await c.get(f"{self.base}/api/power")
                return r.json()
        except Exception:
            return {}

    def _bat_bar(self, pct: int) -> Text:
        filled = int(pct / 5)
        empty  = 20 - filled
        color  = "red" if pct < 20 else "yellow" if pct < 50 else "green"
        return Text("█"*filled + "░"*empty + f" {pct}%", style=color)

    def _render(self, pwr: dict):
        table = Table(box=box.ROUNDED, border_style="green",
                      title="[bold green]Power Status[/]", header_style="bold dim")
        table.add_column("Property",   style="dim",   width=18)
        table.add_column("Value",      style="white", width=30)
        table.add_column("Status",     style="dim",   width=14)

        mode   = pwr.get("mode","--")
        bat    = pwr.get("battery_pct",0)
        v      = pwr.get("battery_v",0.0)
        ma     = pwr.get("current_ma",0)
        cpu    = pwr.get("cpu_mhz",80)
        heap   = pwr.get("free_heap",0)
        uptime = pwr.get("uptime",0)
        low    = pwr.get("low_battery",False)

        mode_icons = {"ECO":"🌿","NORMAL":"⚡","TURBO":"🚀","MODEM_SLEEP":"📡","LIGHT_SLEEP":"💤","DEEP_SLEEP":"🔴"}
        table.add_row("Power Mode",   f"{mode_icons.get(mode,'?')} {mode}", "[green]ACTIVE[/]")
        table.add_row("Battery",      self._bat_bar(bat),    "[red]LOW[/]" if low else "[green]OK[/]")
        table.add_row("Voltage",      f"{v:.2f} V",           "[yellow]WARN[/]" if v<3.5 else "[green]OK[/]")
        table.add_row("Est. Current", f"~{ma} mA",            "")
        table.add_row("CPU Freq",     f"{cpu} MHz",           "")
        table.add_row("Free Heap",    f"{heap//1024} KB",     "[red]LOW[/]" if heap<20000 else "[green]OK[/]")
        table.add_row("Uptime",       self._fmt_uptime(uptime), "")

        self.console.print(table)

        if HAS_PLOTEXT and len(self.history) > 3:
            voltages = [h.get("battery_v",0) for h in self.history]
            plt.clear_data()
            plt.plot(voltages, color="green", marker="braille")
            plt.title("Battery Voltage History")
            plt.xlabel("Sample"); plt.ylabel("Voltage (V)")
            plt.show()

    def _fmt_uptime(self, s):
        h, r = divmod(int(s),3600); m, sec = divmod(r,60)
        return f"{h}h {m}m {sec}s" if h else f"{m}m {sec}s"

    async def run(self):
        self.console.print(Panel("[green]Power Manager[/]", border_style="green"))
        pwr = await self._fetch_power()
        if pwr:
            self.history.append(pwr)
            self._render(pwr)

            self.console.print("\n[dim]Mode options: ECO / NORMAL / TURBO / MODEM_SLEEP / LIGHT_SLEEP / DEEP_SLEEP[/]")
            mode = Prompt.ask("[green]Set power mode (Enter to skip)[/]", default="").strip().upper()
            if mode:
                headers = {"X-Token": self.cfg.get("api_token","")}
                try:
                    async with httpx.AsyncClient(timeout=8) as c:
                        r = await c.post(f"{self.base}/api/power/mode",
                                         json={"mode": mode}, headers=headers)
                    self.console.print(f"[green]Mode set: {r.json()}[/]")
                except Exception as e:
                    self.console.print(f"[red]Error: {e}[/]")
        else:
            self.console.print("[red]Cannot fetch power data[/]")
        Prompt.ask("\n[dim]Press Enter to continue[/]")
