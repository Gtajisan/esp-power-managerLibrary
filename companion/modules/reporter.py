"""
ESP-PowerManager-Pro — modules/reporter.py
Developer: Farhan | ffjisan804@gmail.com
"""
import json
from datetime import datetime
from pathlib  import Path
from rich.panel  import Panel
from rich.prompt import Prompt
import httpx


class ReportGenerator:
    def __init__(self, cfg: dict, console):
        self.cfg     = cfg
        self.console = console
        self.base    = f"http://{cfg['esp_host']}:{cfg['esp_port']}"

    async def run(self):
        self.console.print(Panel("[green]Report Generator[/]", border_style="green"))
        ts = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")

        data = {}
        try:
            async with httpx.AsyncClient(timeout=self.cfg.get("timeout",6)) as c:
                info  = await c.get(f"{self.base}/api/info");   data["info"]    = info.json()
                pwr   = await c.get(f"{self.base}/api/power");  data["power"]   = pwr.json()
                scan  = await c.get(f"{self.base}/api/wifi/scan"); data["scan"] = scan.json()
                logs  = await c.get(f"{self.base}/api/logs");   data["logs"]    = logs.json()
        except Exception as e:
            self.console.print(f"[red]Data fetch error: {e}[/]")

        # JSON report
        json_path = Path("reports") / f"report_{ts}.json"
        Path("reports").mkdir(exist_ok=True)
        json_path.write_text(json.dumps(data, indent=2))

        # HTML report
        html_path = Path("reports") / f"report_{ts}.html"
        html_path.write_text(self._html(data, ts))

        self.console.print(f"[green]✓ JSON report: {json_path}[/]")
        self.console.print(f"[green]✓ HTML report: {html_path}[/]")
        Prompt.ask("\n[dim]Press Enter to continue[/]")

    def _html(self, data: dict, ts: str) -> str:
        info  = data.get("info",{})
        pwr   = data.get("power",{})
        nets  = data.get("scan",[]) or []
        logs  = data.get("logs",[]) or []
        open_count = len([n for n in nets if n.get("enc")=="OPEN"])
        risk_map = {"CRITICAL":"#ff3355","HIGH":"#ff6600","MEDIUM":"#ffaa00","LOW":"#00ccff","SAFE":"#00ff88"}

        net_rows = "".join(f"""<tr>
            <td>{i+1}</td><td>{n.get('ssid','?')}</td><td>{n.get('bssid','?')}</td>
            <td>{n.get('rssi',0)} dBm</td><td>{n.get('channel','?')}</td>
            <td><span style="color:{risk_map.get(n.get('enc','?')=='OPEN' and 'CRITICAL' or 'SAFE','#fff')}">{n.get('enc','?')}</span></td>
            <td style="color:{risk_map.get(n.get('risk','LOW'),'#fff')}">{n.get('risk','?')}</td>
        </tr>""" for i,n in enumerate(nets))

        log_rows = "".join(f"<div class='log-e'>[{e.get('t',0)}s][{e.get('lvl','')}][{e.get('tag','')}] {e.get('msg','')}</div>"
                           for e in logs[-50:])

        return f"""<!DOCTYPE html><html><head><meta charset="UTF-8">
<title>ESP-PowerManager-Pro Report</title>
<style>
*{{box-sizing:border-box;margin:0;padding:0}}
body{{background:#07090f;color:#c9d1d9;font-family:'JetBrains Mono',monospace;font-size:13px;padding:20px}}
h1{{color:#00ff88;margin-bottom:4px}}h2{{color:#00d4ff;margin:20px 0 10px;font-size:14px}}
.meta{{color:#4a5568;font-size:11px;margin-bottom:20px}}
.grid{{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin-bottom:20px}}
.card{{background:#0d1117;border:1px solid #1a2332;border-radius:8px;padding:14px}}
.card .val{{font-size:24px;font-weight:700;color:#00ff88}}.card .lbl{{color:#4a5568;font-size:11px;margin-top:4px}}
table{{width:100%;border-collapse:collapse;background:#0d1117;border-radius:8px;overflow:hidden}}
th{{padding:8px 10px;background:#111827;color:#4a5568;text-align:left;font-size:11px}}
td{{padding:7px 10px;border-bottom:1px solid #1a2332;font-size:12px}}
.log-e{{padding:2px 0;border-bottom:1px solid #111;font-size:11px;color:#8892a4}}
.footer{{margin-top:30px;padding-top:16px;border-top:1px solid #1a2332;color:#4a5568;font-size:11px;text-align:center}}
a{{color:#00ff88}}
</style></head><body>
<h1>ESP-PowerManager-Pro — Security Report</h1>
<div class="meta">Generated: {ts} | Developer: Farhan | ffjisan804@gmail.com | github.com/Gtajisan</div>
<div class="grid">
  <div class="card"><div class="val">{info.get('platform','--')}</div><div class="lbl">Platform</div></div>
  <div class="card"><div class="val">{len(nets)}</div><div class="lbl">Networks Found</div></div>
  <div class="card"><div class="val" style="color:{'#ff3355' if open_count else '#00ff88'}">{open_count}</div><div class="lbl">Open Networks</div></div>
  <div class="card"><div class="val">{pwr.get('battery_pct','--')}%</div><div class="lbl">Battery</div></div>
</div>
<h2>Network Scan Results</h2>
<table><thead><tr><th>#</th><th>SSID</th><th>BSSID</th><th>Signal</th><th>Ch</th><th>Encryption</th><th>Risk</th></tr></thead>
<tbody>{net_rows}</tbody></table>
<h2>Recent Logs</h2><div style="background:#0d1117;border:1px solid #1a2332;border-radius:8px;padding:12px;max-height:300px;overflow-y:auto">{log_rows}</div>
<div class="footer">ESP-PowerManager-Pro v1.0.0 | <a href="mailto:ffjisan804@gmail.com">ffjisan804@gmail.com</a> | For authorized/educational use only</div>
</body></html>"""
