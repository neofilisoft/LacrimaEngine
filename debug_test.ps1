$proc = Start-Process build\tests\simulation\dt_simulation_tests.exe -PassThru -NoNewWindow
Start-Sleep -Seconds 3
if (-not $proc.HasExited) {
    gdb -batch -ex "attach $($proc.Id)" -ex "thread apply all bt" -ex "detach" -ex "quit"
    Stop-Process -Id $proc.Id -Force
}
