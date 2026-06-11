# Linux 上位机

无需第三方 Python 包，支持仿真和 Linux SocketCAN。

```bash
python3 linux_monitor/app.py --source simulation
python3 linux_monitor/app.py --source socketcan --channel can0 --listen 0.0.0.0
```

浏览器打开 `http://127.0.0.1:8088`。真实部署建议用 systemd 运行，并通过防火墙限制访问。

CAN 报文定义见 `docs/can_protocol.md`。systemd 单元文件位于
`linux_monitor/deploy/school-bus-monitor.service`。
