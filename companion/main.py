#!/usr/bin/env python3
"""
╔══════════════════════════════════════════════════════════════╗
║         ESP-PowerManager-Pro  Python Companion               ║
║                    main.py                                   ║
╠══════════════════════════════════════════════════════════════╣
║  Developer : Farhan                                          ║
║  GitHub    : https://github.com/Gtajisan                     ║
║  Email     : ffjisan804@gmail.com                            ║
║  Version   : 1.0.0                                           ║
╚══════════════════════════════════════════════════════════════╝
Based on: espPowerManagement + FARHAN-Shot-v2
FOR ETHICAL / EDUCATIONAL USE ONLY
"""

import sys
import os
import asyncio
import json
import time
from datetime import datetime
from pathlib import Path

# ── Dependency check ───────────────────────────────────────────
REQUIRED = ["rich", "httpx", "pydantic", "plotext", "pyserial"]

def check_deps():
    missing = []
    for pkg in REQUIRED:
        try:
            __import__(pkg.replace("-","_"))
        except ImportError:
            missing.append(pkg)
    if missing:
        print(f"[!] Missing packages: {', '.join(missing)}")
        print(f"[!] Install: pip install {' '.join(missing)}")
        sys.exit(1)

check_deps()

from rich.console import Console
from rich.panel   import Panel
from rich.text    import Text
from rich.table   import Table
from rich.prompt  import Prompt, Confirm
from rich.progress import Progress, SpinnerColumn, TextColumn, BarColumn
from rich import box
import httpx

from modules.scanner        import WiFiScannerModule
from modules.reporter       import ReportGenerator
from modules.network_analyzer import NetworkAnalyzer
from modules.power_stats    import PowerStatsModule
from modules.serial_bridge  import SerialBridge
from dashboard              import LiveDashboard

# ── Config ─────────────────────────────────────────────────────
CONFIG_FILE = Path("config.json")
DEFAULT_CONFIG = {
    "esp_host": "192.168.4.1",
    "esp_port": 80,
    "api_token": "ESP32PRO-TOKEN-2024",
    "timeout": 8,
    "auto_refresh": 3,
    "serial_baud": 115200,
}

console = Console()

# ── Config loader ──────────────────────────────────────────────
def load_config() -> dict:
    if CONFIG_FILE.exists():
        try:
            return {**DEFAULT_CONFIG, **json.loads(CONFIG_FILE.read_text())}
        except Exception:
            pass
    CONFIG_FILE.write_text(json.dumps(DEFAULT_CONFIG, indent=2))
    return DEFAULT_CONFIG.copy()

def save_config(cfg: dict):
    CONFIG_FILE.write_text(json.dumps(cfg, indent=2))

# ── Banner ─────────────────────────────────────────────────────
def print_banner():
    console.clear()
    banner = Text()
    banner.append("  ███████╗███████╗██████╗       ██████╗ ██████╗  ██████╗ \n", "bold cyan")
    banner.append("  ██╔════╝██╔════╝██╔══██╗      ██╔══██╗██╔══██╗██╔═══██╗\n", "bold cyan")
    banner.append("  █████╗  ███████╗██████╔╝█████╗██████╔╝██████╔╝██║   ██║\n", "bold green")
    banner.append("  ██╔══╝  ╚════██║██╔═══╝ ╚════╝██╔═══╝ ██╔══██╗██║   ██║\n", "bold green")
    banner.append("  ███████╗███████║██║           ██║     ██║  ██║╚██████╔╝\n", "bold cyan")
    banner.append("  ╚══════╝╚══════╝╚═╝           ╚═╝     ╚═╝  ╚═╝ ╚═════╝ \n", "bold cyan")
    banner.append("\n  ESP-PowerManager-Pro  v1.0.0  |  Python Companion\n", "bold white")
    banner.append(f"  Developer: Farhan  |  ffjisan804@gmail.com\n", "dim")
    banner.append(f"  github.com/Gtajisan  |  {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}\n", "dim")
    banner.append("\n  ⚠  FOR ETHICAL / EDUCATIONAL USE ON AUTHORIZED NETWORKS ONLY\n", "bold yellow")

    console.print(Panel(banner, border_style="green", padding=(0,2)))

# ── Connection test ────────────────────────────────────────────
async def test_connection(cfg: dict) -> bool:
    url = f"http://{cfg['esp_host']}:{cfg['esp_port']}/health"
    try:
        async with httpx.AsyncClient(timeout=cfg["timeout"]) as client:
            r = await client.get(url)
            return r.status_code == 200
    except Exception:
        return False

# ── Main menu ──────────────────────────────────────────────────
def show_menu(cfg: dict, connected: bool) -> str:
    status_color = "green" if connected else "red"
    status_text  = "● CONNECTED" if connected else "○ DISCONNECTED"

    table = Table(box=box.ROUNDED, border_style="green", show_header=False, padding=(0,2))
    table.add_column("Option", style="cyan bold", width=4)
    table.add_column("Feature", style="white")
    table.add_column("Status", style="dim", width=14)

    table.add_row("1", "⬡  Live Dashboard",          "[green]REAL-TIME[/]")
    table.add_row("2", "◎  WiFi Scanner",             "[cyan]SCAN[/]")
    table.add_row("3", "🔍  Network Analyzer",         "[yellow]ANALYZE[/]")
    table.add_row("4", "⚡  Power Manager",            "[green]MONITOR[/]")
    table.add_row("5", "◈  Packet Monitor",           "[cyan]SNIFF[/]")
    table.add_row("6", "👥  Client Tracker",           "[white]LIST[/]")
    table.add_row("7", "⚔   Attack Console",           "[red]PENTEST[/]")
    table.add_row("8", "📄  Generate Report",          "[green]EXPORT[/]")
    table.add_row("9", "🔌  Serial Bridge",            "[cyan]UART[/]")
    table.add_row("C", "⚙   Configure ESP Host",       "[dim]SETUP[/]")
    table.add_row("0", "✕   Exit",                     "[dim]QUIT[/]")

    esp_info = f"http://{cfg['esp_host']}:{cfg['esp_port']}"
    console.print(Panel(table,
        title=f"[bold green]ESP-PowerManager-Pro[/]  [{status_color}]{status_text}[/]  [dim]{esp_info}[/]",
        border_style="green", padding=(1,2)))

    return Prompt.ask("\n  [green]Select option[/]", default="1").strip().upper()

# ── Menu actions ──────────────────────────────────────────────
async def run_dashboard(cfg):
    dash = LiveDashboard(cfg)
    await dash.run()

async def run_scanner(cfg):
    scanner = WiFiScannerModule(cfg, console)
    await scanner.run()

async def run_analyzer(cfg):
    analyzer = NetworkAnalyzer(cfg, console)
    await analyzer.run()

async def run_power(cfg):
    power = PowerStatsModule(cfg, console)
    await power.run()

async def run_packets(cfg):
    console.print(Panel("[cyan]Packet Monitor[/] — connects to ESP32 sniffer",
                        border_style="cyan"))
    from modules.scanner import WiFiScannerModule
    scanner = WiFiScannerModule(cfg, console)
    await scanner.show_packet_stats()

async def run_clients(cfg):
    url = f"http://{cfg['esp_host']}:{cfg['esp_port']}/api/wifi/clients"
    try:
        async with httpx.AsyncClient(timeout=cfg["timeout"]) as client:
            r = await client.get(url)
            data = r.json()
        table = Table(title="Connected Clients", box=box.ROUNDED, border_style="cyan")
        table.add_column("MAC Address", style="cyan")
        table.add_column("IP", style="green")
        table.add_column("RSSI", style="yellow")
        clients = data.get("clients", [])
        if not clients:
            console.print("[yellow]No clients connected[/]")
        else:
            for c in clients:
                table.add_row(c.get("mac","--"), c.get("ip","--"), str(c.get("rssi","--")))
            console.print(table)
    except Exception as e:
        console.print(f"[red]Error: {e}[/]")
    Prompt.ask("\n[dim]Press Enter to continue[/]")

async def run_attack(cfg):
    console.print(Panel(
        "[bold red]⚠ ETHICAL USE WARNING[/]\n\n"
        "These tools are for [bold]authorized penetration testing ONLY[/].\n"
        "Use only on networks you own or have explicit written permission to test.\n"
        "Unauthorized use is [bold red]ILLEGAL[/] and may result in criminal prosecution.",
        border_style="red", title="[red]Attack Console[/]"))

    if not Confirm.ask("[red]I confirm I have authorization to test the target network[/]"):
        return

    console.print("\n[dim]1[/] Deauth Attack  [dim]2[/] Beacon Flood  [dim]3[/] Stop All  [dim]0[/] Back")
    choice = Prompt.ask("[red]Attack>[/]").strip()

    headers = {"X-Token": cfg["api_token"], "Content-Type": "application/json"}

    if choice == "1":
        bssid = Prompt.ask("[cyan]Target BSSID (AA:BB:CC:DD:EE:FF)[/]")
        ch    = Prompt.ask("[cyan]Channel[/]", default="6")
        count = Prompt.ask("[cyan]Frame count[/]", default="100")
        payload = {"bssid": bssid, "channel": int(ch), "count": int(count)}
        with Progress(SpinnerColumn(), TextColumn("[red]Sending deauth frames...")) as p:
            p.add_task("", total=None)
            try:
                async with httpx.AsyncClient(timeout=30) as client:
                    r = await client.post(
                        f"http://{cfg['esp_host']}/api/attack/deauth",
                        json=payload, headers=headers)
                console.print(f"[green]Result: {r.json()}[/]")
            except Exception as e:
                console.print(f"[red]Error: {e}[/]")

    elif choice == "2":
        ssid  = Prompt.ask("[cyan]Fake SSID[/]", default="TestNetwork")
        ch    = Prompt.ask("[cyan]Channel[/]", default="6")
        count = Prompt.ask("[cyan]Beacon count[/]", default="50")
        payload = {"ssid": ssid, "channel": int(ch), "count": int(count)}
        try:
            async with httpx.AsyncClient(timeout=30) as client:
                r = await client.post(
                    f"http://{cfg['esp_host']}/api/attack/beacon",
                    json=payload, headers=headers)
            console.print(f"[green]Result: {r.json()}[/]")
        except Exception as e:
            console.print(f"[red]Error: {e}[/]")

    elif choice == "3":
        async with httpx.AsyncClient(timeout=cfg["timeout"]) as client:
            await client.post(f"http://{cfg['esp_host']}/api/attack/stop", headers=headers)
        console.print("[green]All attacks stopped[/]")

    Prompt.ask("\n[dim]Press Enter to continue[/]")

async def run_report(cfg):
    reporter = ReportGenerator(cfg, console)
    await reporter.run()

async def run_serial(cfg):
    bridge = SerialBridge(cfg, console)
    await bridge.run()

def configure_host(cfg):
    console.print(Panel("[cyan]Configure ESP32 Connection[/]", border_style="cyan"))
    cfg["esp_host"]  = Prompt.ask("ESP32 IP address", default=cfg["esp_host"])
    cfg["esp_port"]  = int(Prompt.ask("Port", default=str(cfg["esp_port"])))
    cfg["api_token"] = Prompt.ask("API Token", default=cfg["api_token"])
    cfg["timeout"]   = int(Prompt.ask("Timeout (seconds)", default=str(cfg["timeout"])))
    save_config(cfg)
    console.print("[green]Config saved![/]")
    time.sleep(1)

# ── Main async loop ────────────────────────────────────────────
async def main():
    cfg = load_config()
    Path("logs").mkdir(exist_ok=True)
    Path("reports").mkdir(exist_ok=True)

    while True:
        print_banner()
        connected = await test_connection(cfg)

        if not connected:
            console.print(f"\n  [yellow]⚠ Cannot reach ESP32 at {cfg['esp_host']}:{cfg['esp_port']}[/]")
            console.print(f"  [dim]Connect to WiFi: {cfg.get('ap_ssid','ESP-PwrMgr-Pro')}  then re-run[/]\n")

        choice = show_menu(cfg, connected)

        if   choice == "0": break
        elif choice == "C": configure_host(cfg); continue
        elif choice == "1": await run_dashboard(cfg)
        elif choice == "2": await run_scanner(cfg)
        elif choice == "3": await run_analyzer(cfg)
        elif choice == "4": await run_power(cfg)
        elif choice == "5": await run_packets(cfg)
        elif choice == "6": await run_clients(cfg)
        elif choice == "7": await run_attack(cfg)
        elif choice == "8": await run_report(cfg)
        elif choice == "9": await run_serial(cfg)
        else:
            console.print("[dim]Unknown option[/]")
            time.sleep(0.5)

    console.print("\n[green]ESP-PowerManager-Pro — Goodbye![/]\n")

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n\n[!] Interrupted. Exiting...")
        sys.exit(0)
