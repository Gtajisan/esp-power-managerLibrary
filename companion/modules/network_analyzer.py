"""
ESP-PowerManager-Pro — modules/network_analyzer.py
Developer: Farhan | ffjisan804@gmail.com
Vulnerability fingerprinting & risk assessment
"""
import asyncio
from rich.table  import Table
from rich.panel  import Panel
from rich.text   import Text
from rich.prompt import Prompt
from rich        import box
import httpx

# Known vulnerable default SSIDs / patterns
VULN_PATTERNS = [
    ("NETGEAR",    "Default Netgear SSID",    "HIGH",    "Change default SSID and credentials"),
    ("dlink",      "Default D-Link SSID",      "HIGH",    "Update firmware, change credentials"),
    ("linksys",    "Default Linksys SSID",     "HIGH",    "Change default SSID and password"),
    ("TP-LINK",    "Default TP-Link SSID",     "MEDIUM",  "Change SSID and use WPA2"),
    ("Huawei",     "Default Huawei SSID",      "MEDIUM",  "Update firmware and change credentials"),
    ("ASUS",       "Default ASUS SSID",        "MEDIUM",  "Use WPA3 if available"),
    ("HOME-",      "ISP default SSID pattern", "MEDIUM",  "Change to custom SSID and strong password"),
    ("XFINITY",    "Comcast public hotspot",   "LOW",     "Use VPN on public networks"),
    ("Spectrum",   "ISP default SSID",         "LOW",     "Ensure private network is secured"),
]

OUI_DB = {
    "00:50:F2": "Microsoft",   "18:FE:34": "Espressif",
    "AC:D1:B8": "TP-Link",     "F8:1A:67": "TP-Link",
    "DC:EF:09": "Huawei",      "CC:08:FB": "Cisco",
    "00:23:69": "Linksys",     "C0:4A:00": "ASUS",
    "B0:6E:BF": "D-Link",      "00:26:B6": "Netgear",
    "A4:2B:B0": "Xiaomi",      "B4:EE:B4": "Motorola",
    "FC:EC:DA": "Ubiquiti",    "00:17:F2": "Apple",
}


class NetworkAnalyzer:
    def __init__(self, cfg: dict, console):
        self.cfg     = cfg
        self.console = console
        self.base    = f"http://{cfg['esp_host']}:{cfg['esp_port']}"

    async def _get_networks(self) -> list:
        try:
            async with httpx.AsyncClient(timeout=self.cfg.get("timeout",6)) as c:
                r = await c.get(f"{self.base}/api/wifi/scan")
                d = r.json()
                return d if isinstance(d, list) else []
        except Exception as e:
            self.console.print(f"[red]Cannot fetch scan data: {e}[/]")
            return []

    def _analyze(self, nets: list) -> list:
        results = []
        for n in nets:
            findings = []
            ssid     = n.get("ssid","")
            enc      = n.get("enc","?")
            wps      = n.get("wps", False)
            rssi     = n.get("rssi", -100)

            # Encryption checks
            if enc == "OPEN":
                findings.append(("CRITICAL", "No encryption", "Immediately enable WPA2/WPA3"))
            elif enc == "WEP":
                findings.append(("HIGH", "WEP is broken (crackable in <60s)", "Upgrade to WPA2/WPA3"))
            elif enc == "WPA":
                findings.append(("MEDIUM", "WPA TKIP has known vulnerabilities", "Upgrade to WPA2/WPA3"))

            # WPS check
            if wps:
                findings.append(("MEDIUM", "WPS enabled (susceptible to Pixie Dust)", "Disable WPS in router settings"))

            # SSID pattern matching
            for pattern, desc, severity, fix in VULN_PATTERNS:
                if pattern.lower() in ssid.lower():
                    findings.append((severity, desc, fix))

            # Signal strength (high signal = closer, easier to attack)
            if rssi > -40:
                findings.append(("LOW", "Very strong signal — device is nearby", "Ensure physical security"))

            # Vendor lookup
            bssid  = n.get("bssid","")
            vendor = OUI_DB.get(bssid[:8].upper(), n.get("vendor","Unknown"))

            risk = self._calc_risk(findings)
            results.append({**n, "findings": findings, "vendor_resolved": vendor, "calc_risk": risk})
        return results

    def _calc_risk(self, findings: list) -> str:
        if any(f[0]=="CRITICAL" for f in findings): return "CRITICAL"
        if any(f[0]=="HIGH"     for f in findings): return "HIGH"
        if any(f[0]=="MEDIUM"   for f in findings): return "MEDIUM"
        if any(f[0]=="LOW"      for f in findings): return "LOW"
        return "SAFE"

    def _render(self, analyzed: list):
        risk_colors = {"CRITICAL":"bold red","HIGH":"red","MEDIUM":"yellow","LOW":"cyan","SAFE":"bold green"}

        summary = Table(title="[bold]Network Risk Matrix[/]", box=box.ROUNDED,
                        border_style="yellow", header_style="bold dim")
        summary.add_column("SSID",     width=22)
        summary.add_column("ENC",      width=9)
        summary.add_column("Risk",     width=10)
        summary.add_column("Issues",   width=5,  justify="center")
        summary.add_column("Vendor",   width=12, style="dim")
        summary.add_column("Top Finding", width=40)

        for n in analyzed:
            risk     = n["calc_risk"]
            findings = n["findings"]
            top_find = findings[0][1] if findings else "None"
            summary.add_row(
                Text(n.get("ssid","?")[:22], "white"),
                Text(n.get("enc","?"), risk_colors.get(n.get("enc","?")=="OPEN" and "CRITICAL" or "white","white")),
                Text(risk, style=risk_colors.get(risk,"white")),
                Text(str(len(findings)), style="red" if findings else "dim"),
                n.get("vendor_resolved","?")[:12],
                Text(top_find[:40], "yellow" if findings else "dim"),
            )
        self.console.print(summary)

        # Detailed view for high-risk networks
        high_risk = [n for n in analyzed if n["calc_risk"] in ("CRITICAL","HIGH")]
        if high_risk:
            self.console.print(f"\n[bold red]⚠ {len(high_risk)} High-Risk Networks Detected[/]\n")
            for n in high_risk[:5]:
                detail = Table(box=box.SIMPLE, show_header=False, padding=(0,1))
                detail.add_column("", style="dim", width=12)
                detail.add_column("")
                detail.add_row("SSID",    n.get("ssid","?"))
                detail.add_row("BSSID",   n.get("bssid","?"))
                detail.add_row("Channel", str(n.get("channel","?")))
                for sev, desc, fix in n["findings"]:
                    detail.add_row(f"[{risk_colors.get(sev,sev)}]{sev}[/]",
                                    f"{desc}\n  [dim]→ {fix}[/]")
                self.console.print(Panel(detail,
                    title=f"[red]{n.get('ssid','?')}[/]",
                    border_style="red", padding=(0,1)))

    async def run(self):
        self.console.print(Panel("[yellow]Network Vulnerability Analyzer[/]",
                                  border_style="yellow"))
        nets = await self._get_networks()
        if not nets:
            self.console.print("[yellow]No scan data. Run WiFi scan first.[/]")
            Prompt.ask("\n[dim]Press Enter to continue[/]")
            return
        analyzed = self._analyze(nets)
        self._render(analyzed)
        Prompt.ask("\n[dim]Press Enter to continue[/]")
