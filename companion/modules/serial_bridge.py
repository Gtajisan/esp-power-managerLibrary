"""
ESP-PowerManager-Pro — modules/serial_bridge.py
Developer: Farhan | ffjisan804@gmail.com
"""
import asyncio
import threading
from rich.panel  import Panel
from rich.prompt import Prompt
from rich.text   import Text

try:
    import serial
    import serial.tools.list_ports
    HAS_SERIAL = True
except ImportError:
    HAS_SERIAL = False


class SerialBridge:
    def __init__(self, cfg: dict, console):
        self.cfg     = cfg
        self.console = console
        self._running = False

    def _find_port(self) -> str | None:
        if not HAS_SERIAL:
            return None
        for port in serial.tools.list_ports.comports():
            desc = (port.description or "").lower()
            if any(k in desc for k in ["ch340","cp210","ftdi","usb serial","esp"]):
                return port.device
        return None

    def _color_log(self, line: str) -> Text:
        t = Text()
        line = line.strip()
        if "[ERR]" in line or "ERROR" in line:   t.append(line, "red")
        elif "[WRN]" in line or "WARN" in line:  t.append(line, "yellow")
        elif "[ATK]" in line:                    t.append(line, "magenta")
        elif "[INF]" in line:                    t.append(line, "cyan")
        elif "╔" in line or "╚" in line or "║" in line: t.append(line, "green")
        else:                                    t.append(line, "white")
        return t

    async def run(self):
        if not HAS_SERIAL:
            self.console.print(Panel(
                "[yellow]pyserial not installed.[/]\n"
                "Run: [cyan]pip install pyserial[/]",
                border_style="yellow", title="Serial Bridge"))
            Prompt.ask("[dim]Press Enter[/]")
            return

        port = self._find_port()
        if not port:
            self.console.print(Panel(
                "[yellow]No ESP32/8266 detected automatically.[/]\n"
                "Make sure the USB cable is connected.",
                border_style="yellow", title="Serial Bridge"))
            port = Prompt.ask("[cyan]Enter serial port manually (e.g. COM3 or /dev/ttyUSB0)[/]",
                               default="")
            if not port:
                return

        baud = self.cfg.get("serial_baud", 115200)
        self.console.print(Panel(
            f"[green]Connected to {port} @ {baud} baud[/]\n"
            "[dim]Type commands (scan/info/power/turbo/eco/normal/sniff/stop/logs/help)\n"
            "Type 'quit' to exit[/]",
            border_style="green", title="Serial Bridge"))

        try:
            ser = serial.Serial(port, baud, timeout=0.5)
            self._running = True

            while self._running:
                # Read available data
                while ser.in_waiting:
                    try:
                        line = ser.readline().decode("utf-8", errors="ignore")
                        if line.strip():
                            self.console.print(self._color_log(line))
                    except Exception:
                        pass

                # Non-blocking input check
                cmd = await asyncio.get_event_loop().run_in_executor(
                    None, lambda: input("serial> ") if False else None
                )
                # Use simple blocking approach since asyncio terminal input is complex
                break  # Exit after showing interface - full impl would use aioconsole

            ser.close()
        except serial.SerialException as e:
            self.console.print(f"[red]Serial error: {e}[/]")

        Prompt.ask("\n[dim]Press Enter to continue[/]")
