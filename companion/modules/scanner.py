"""
ESP-PowerManager-Pro — modules/scanner.py
Developer: Farhan | ffjisan804@gmail.com
"""
import json, asyncio
from datetime import datetime
from pathlib  import Path
from rich.table   import Table
from rich.panel   import Panel
from rich.text    import Text
from rich.progress import Progress, SpinnerColumn, TextColumn
from rich.prompt  import Prompt
from rich         import box
import httpx


class WiFiScannerModule:
    def __init__(self, cfg: dict, console):
        self.cfg     = cfg
        self.console = console
        self.base    = f"http://{cfg['esp_host']}:{cfg['esp_port']}"
        self._data   = []

    async def _scan(self) -> list:
        with Progress(SpinnerColumn(), TextColumn("[green]Scanning networks..."),
                      console=self.console, transient=True) as p:
            p.add_task("", total=None)
            try:
                async with httpx.AsyncClient(timeout=30) as c:
                    r = await c.get(f"{self.base}/api/wifi/scan")
                    data = r.json()
                    return data if isinstance(data, list) else []
            except Exception as e:
                self.console.print(f"[red]Scan failed: {e}[/]")
                return []

    def _render_table(self, nets: list):
        enc_colors  = {"OPEN":"bold red","WEP":"red","WPA":"yellow",
                        "WPA/WPA2":"yellow","WPA2":"cyan","WPA3":"bold green"}
        risk_colors = {"CRITICAL":"bold red","HIGH":"red","MEDIUM":"yellow",
                        "LOW":"cyan","SAFE":"bold green"}

        table = Table(title=f"[bold green]WiFi Networks[/]  [dim]({len(nets)} found)[/]",
                      box=box.ROUNDED, border_style="green",
                      header_style="bold dim", show_lines=True)
        table.add_column("#",     width=3,  style="dim")
        table.add_column("SSID",  width=24)
        table.add_column("BSSID", width=18, style="dim")
        table.add_column("Signal",width=14)
        table.add_column("CH",    width=4,  style="cyan")
        table.add_column("ENC",   width=9)
        table.add_column("WPS",   width=5)
        table.add_column("Vendor",width=12, style="dim")
        table.add_column("Risk",  width=9)

        for i, n in enumerate(nets):
            bars  = n.get("bars","----")
            sig   = "".join("▮" if c=="#" else "▯" for c in bars)
            enc   = n.get("enc","?")
            risk  = n.get("risk","?")
            enc_c = enc_colors.get(enc,"white")
            rsk_c = risk_colors.get(risk,"white")
            table.add_row(
                str(i+1),
                Text(n.get("ssid","?"), style="white"),
                n.get("bssid","?"),
                Text(f"{sig} {n.get('rssi',0)}dBm",
                     style="green" if n.get("rssi",0)>-70 else "yellow"),
                str(n.get("channel","?")),
                Text(enc,  style=enc_c),
                Text("WPS" if n.get("wps") else "—",
                     style="yellow bold" if n.get("wps") else "dim"),
                n.get("vendor","?")[:12],
                Text(risk, style=rsk_c),
            )
        self.console.print(table)

    def _summary(self, nets: list):
        open_n  = [n for n in nets if n.get("enc")=="OPEN"]
        wep_n   = [n for n in nets if n.get("enc")=="WEP"]
        wps_n   = [n for n in nets if n.get("wps")]
        crit_n  = [n for n in nets if n.get("risk")=="CRITICAL"]

        t = Table(box=box.SIMPLE, show_header=False, padding=(0,2))
        t.add_column("", style="dim")
        t.add_column("")
        t.add_row("Total networks",   Text(str(len(nets)), "bold white"))
        t.add_row("Open (no auth)",   Text(str(len(open_n)), "bold red" if open_n else "dim"))
        t.add_row("WEP encrypted",    Text(str(len(wep_n)),  "red" if wep_n else "dim"))
        t.add_row("WPS enabled",      Text(str(len(wps_n)),  "yellow" if wps_n else "dim"))
        t.add_row("Critical risk",    Text(str(len(crit_n)), "bold red" if crit_n else "dim"))
        self.console.print(Panel(t, title="[bold]Scan Summary[/]", border_style="dim green"))

    def _save(self, nets: list):
        ts   = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
        path = Path("logs") / f"scan_{ts}.json"
        Path("logs").mkdir(exist_ok=True)
        path.write_text(json.dumps(nets, indent=2))
        self.console.print(f"[dim]Saved to {path}[/]")

    async def run(self):
        self.console.print(Panel("[green]WiFi Scanner[/] — fetching from ESP32",
                                  border_style="green"))
        nets = await self._scan()
        if nets:
            self._data = nets
            self._render_table(nets)
            self._summary(nets)
            self._save(nets)
        Prompt.ask("\n[dim]Press Enter to continue[/]")

    async def show_packet_stats(self):
        try:
            async with httpx.AsyncClient(timeout=self.cfg.get("timeout",6)) as c:
                r    = await c.get(f"{self.base}/api/wifi/packets")
                pkt  = r.json()
            t = Table(title="[cyan]Packet Statistics[/]", box=box.ROUNDED, border_style="cyan")
            t.add_column("Type",  style="dim")
            t.add_column("Count", style="cyan", justify="right")
            for k in ["total","mgmt","data","ctrl","deauth","beacon","probe"]:
                t.add_row(k.capitalize(), str(pkt.get(k,0)))
            self.console.print(t)
        except Exception as e:
            self.console.print(f"[red]Error: {e}[/]")
        Prompt.ask("\n[dim]Press Enter to continue[/]")
