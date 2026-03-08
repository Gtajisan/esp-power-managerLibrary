"""
ESP-PowerManager-Pro — dashboard.py
Developer: Farhan | ffjisan804@gmail.com
Rich live dashboard with real-time ESP32 data
"""
import asyncio
from datetime import datetime
from rich.console   import Console
from rich.live      import Live
from rich.layout    import Layout
from rich.panel     import Panel
from rich.table     import Table
from rich.text      import Text
from rich.progress  import BarColumn, Progress, TextColumn
from rich.prompt    import Prompt
from rich           import box
import httpx


class LiveDashboard:
    def __init__(self, cfg: dict):
        self.cfg     = cfg
        self.console = Console()
        self.base    = f"http://{cfg['esp_host']}:{cfg['esp_port']}"
        self.headers = {"X-Token": cfg.get("api_token","ESP32PRO-TOKEN-2024")}
        self._running = True
        self._data: dict = {}

    async def _fetch(self) -> None:
        try:
            async with httpx.AsyncClient(timeout=self.cfg.get("timeout",6)) as c:
                results = await asyncio.gather(
                    c.get(f"{self.base}/api/info"),
                    c.get(f"{self.base}/api/power"),
                    c.get(f"{self.base}/api/wifi/scan"),
                    c.get(f"{self.base}/api/wifi/packets"),
                    c.get(f"{self.base}/api/logs"),
                    return_exceptions=True
                )
            self._data["info"]    = results[0].json() if not isinstance(results[0], Exception) else {}
            self._data["power"]   = results[1].json() if not isinstance(results[1], Exception) else {}
            self._data["scan"]    = results[2].json() if not isinstance(results[2], Exception) else []
            self._data["packets"] = results[3].json() if not isinstance(results[3], Exception) else {}
            self._data["logs"]    = results[4].json() if not isinstance(results[4], Exception) else []
            self._data["online"]  = True
        except Exception:
            self._data["online"] = False

    def _make_layout(self) -> Layout:
        layout = Layout()
        layout.split_column(
            Layout(name="header", size=3),
            Layout(name="body"),
            Layout(name="footer", size=3),
        )
        layout["body"].split_row(
            Layout(name="left",   ratio=2),
            Layout(name="right",  ratio=3),
        )
        layout["left"].split_column(
            Layout(name="system"),
            Layout(name="power"),
        )
        layout["right"].split_column(
            Layout(name="networks"),
            Layout(name="bottom"),
        )
        layout["bottom"].split_row(
            Layout(name="packets"),
            Layout(name="logs"),
        )
        return layout

    def _header(self) -> Panel:
        status = "[green]● ONLINE[/]" if self._data.get("online") else "[red]○ OFFLINE[/]"
        now    = datetime.now().strftime("%H:%M:%S")
        t = Text()
        t.append("  ESP-PowerManager-Pro  ", "bold green")
        t.append("v1.0.0  ", "dim")
        t.append(f"│  {status}  │  ", "")
        t.append(f"{now}  │  ", "dim")
        t.append("Press Ctrl+C to exit", "dim")
        return Panel(t, style="on #0d1117", border_style="green")

    def _footer(self) -> Panel:
        t = Text()
        t.append("  Developer: Farhan  ", "green")
        t.append("│  ffjisan804@gmail.com  ", "dim")
        t.append("│  github.com/Gtajisan  ", "cyan")
        t.append("│  For educational/authorized use only", "yellow")
        return Panel(t, style="on #0d1117", border_style="dim green")

    def _system_panel(self) -> Panel:
        info  = self._data.get("info", {})
        table = Table(box=None, show_header=False, padding=(0,1))
        table.add_column("Key",   style="dim",   width=12)
        table.add_column("Value", style="white")

        def row(k, v, style="white"):
            table.add_row(k, Text(str(v), style=style))

        row("Platform",   info.get("platform","--"),           "bold cyan")
        row("Chip",       info.get("chip","--"),                "cyan")
        row("CPU Freq",   str(info.get("cpu_mhz","--"))+" MHz", "green")
        row("MAC",        info.get("mac","--"),                 "dim")
        row("Networks",   info.get("networks",0),               "yellow")
        row("Clients",    info.get("clients",0),                "cyan")
        row("Uptime",     self._fmt_uptime(info.get("uptime",0)))
        heap_free  = info.get("free_heap",0)
        heap_total = info.get("total_heap",80000) or 80000
        heap_pct   = int(heap_free/heap_total*100)
        row("Free Heap",  f"{heap_free//1024}KB ({heap_pct}%)", "green" if heap_pct>30 else "yellow")
        temp = info.get("temp")
        if temp:
            row("CPU Temp",  f"{temp}°C", "green" if temp<70 else "red")
        return Panel(table, title="[bold]System Info[/]", border_style="cyan", padding=(0,1))

    def _power_panel(self) -> Panel:
        pwr   = self._data.get("power", {})
        table = Table(box=None, show_header=False, padding=(0,1))
        table.add_column("", style="dim", width=12)
        table.add_column("", style="white")

        mode  = pwr.get("mode","--")
        bat   = pwr.get("battery_pct",0)
        v     = pwr.get("battery_v",0.0)
        ma    = pwr.get("current_ma",0)
        low   = pwr.get("low_battery", False)
        cpu   = pwr.get("cpu_mhz",80)

        mode_icons = {"ECO":"🌿","NORMAL":"⚡","TURBO":"🚀","MODEM_SLEEP":"📡","LIGHT_SLEEP":"💤","DEEP_SLEEP":"🔴"}
        table.add_row("Mode", Text(f"{mode_icons.get(mode,'?')} {mode}", style="bold green"))
        table.add_row("Battery", Text(f"{bat}%  {v:.2f}V", style="red" if low else "green"))
        table.add_row("Current", Text(f"~{ma} mA", style="yellow"))
        table.add_row("CPU",     Text(f"{cpu} MHz", style="cyan"))
        bat_bar = "█" * int(bat/10) + "░" * (10 - int(bat/10))
        bat_style = "red" if bat<20 else "yellow" if bat<50 else "green"
        table.add_row("Level", Text(f"[{bat_bar}] {bat}%", style=bat_style))
        return Panel(table, title="[bold]Power[/]", border_style="green", padding=(0,1))

    def _networks_panel(self) -> Panel:
        nets = self._data.get("scan", [])
        if not isinstance(nets, list): nets = []

        table = Table(box=box.SIMPLE, header_style="bold dim",
                      show_edge=False, padding=(0,1))
        table.add_column("#",    width=3,  style="dim")
        table.add_column("SSID", width=22)
        table.add_column("SIG",  width=7)
        table.add_column("CH",   width=4,  style="cyan")
        table.add_column("ENC",  width=8)
        table.add_column("RISK", width=9)

        enc_colors = {"OPEN":"red","WEP":"red","WPA":"yellow","WPA2":"cyan","WPA3":"green"}
        risk_colors = {"CRITICAL":"bold red","HIGH":"red","MEDIUM":"yellow","LOW":"cyan","SAFE":"green"}

        for i, n in enumerate(nets[:12]):
            bars = n.get("bars","----")
            sig  = "".join("▮" if c=="#" else "▯" for c in bars)
            enc  = n.get("enc","?")
            risk = n.get("risk","?")
            table.add_row(
                str(i+1),
                Text(n.get("ssid","?")[:22], style="white"),
                Text(sig + f" {n.get('rssi',0)}dBm", style="green" if len([c for c in bars if c=='#'])>2 else "yellow"),
                str(n.get("channel","?")),
                Text(enc, style=enc_colors.get(enc,"white")),
                Text(risk, style=risk_colors.get(risk,"white")),
            )
        if not nets:
            table.add_row("—","[dim]No scan data[/]","","","","")

        return Panel(table, title=f"[bold]WiFi Networks[/]  [dim]({len(nets)} found)[/]",
                     border_style="green", padding=(0,1))

    def _packets_panel(self) -> Panel:
        pkt = self._data.get("packets", {})
        table = Table(box=None, show_header=False, padding=(0,1))
        table.add_column("", style="dim", width=10)
        table.add_column("", style="white")

        table.add_row("Total",   Text(str(pkt.get("total",0)),  style="bold cyan"))
        table.add_row("Mgmt",    str(pkt.get("mgmt",0)))
        table.add_row("Data",    str(pkt.get("data",0)))
        table.add_row("Deauth",  Text(str(pkt.get("deauth",0)), style="red"))
        table.add_row("Beacon",  Text(str(pkt.get("beacon",0)), style="purple"))
        table.add_row("Probe",   str(pkt.get("probe",0)))
        table.add_row("Channel", Text(str(pkt.get("channel",1)), style="yellow"))
        sniff = pkt.get("sniffing", False)
        table.add_row("Status",  Text("ACTIVE" if sniff else "IDLE",
                                       style="green" if sniff else "dim"))
        return Panel(table, title="[bold]Packets[/]", border_style="cyan", padding=(0,1))

    def _logs_panel(self) -> Panel:
        logs = self._data.get("logs", [])
        if not isinstance(logs, list): logs = []

        lvl_colors = {"INF":"cyan","WRN":"yellow","ERR":"red","ATK":"magenta","DBG":"dim"}
        text = Text()
        for entry in logs[-15:]:
            lvl = entry.get("lvl","INF")
            color = lvl_colors.get(lvl, "white")
            text.append(f"[{entry.get('t',0)}s]", "dim")
            text.append(f"[{lvl}]", color)
            text.append(f"[{entry.get('tag','?')}] ", "dim")
            text.append(entry.get("msg","") + "\n", "white")
        if not text._spans:
            text.append("[dim]No logs yet...[/]")
        return Panel(text, title="[bold]Log Stream[/]", border_style="dim green", padding=(0,1))

    def _fmt_uptime(self, s: int) -> str:
        h, r = divmod(int(s), 3600)
        m, sec = divmod(r, 60)
        return f"{h}h {m}m {sec}s" if h else f"{m}m {sec}s"

    def _build(self, layout: Layout):
        layout["header"].update(self._header())
        layout["footer"].update(self._footer())
        layout["system"].update(self._system_panel())
        layout["power"].update(self._power_panel())
        layout["networks"].update(self._networks_panel())
        layout["packets"].update(self._packets_panel())
        layout["logs"].update(self._logs_panel())

    async def run(self):
        layout = self._make_layout()
        await self._fetch()
        self._build(layout)

        with Live(layout, refresh_per_second=1, screen=True) as live:
            try:
                while True:
                    await asyncio.sleep(self.cfg.get("auto_refresh", 3))
                    await self._fetch()
                    self._build(layout)
            except KeyboardInterrupt:
                pass
