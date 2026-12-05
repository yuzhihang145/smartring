SET PATH=C:\Keil_v5\ARM\ARMCC\Bin;C:\Program Files\Microsoft\jdk-17.0.18.8-hotspot\bin;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0\;C:\Windows\System32\OpenSSH\;C:\Program Files\dotnet\;C:\Program Files (x86)\NVIDIA Corporation\PhysX\Common;C:\Program Files\NVIDIA Corporation\NVIDIA App\NvDLISR;C:\msys64\ucrt64\bin;C:\Users\www18\AppData\Local\Microsoft\WindowsApps;D:\Microsoft VS Code\bin;C:\Users\www18\AppData\Local\GitHubCopilotCLI\;D:\Microsoft VS Code\bin\copilot-shim
SET CPU_TYPE=STM32F103ZE
SET CPU_VENDOR=STMicroelectronics
SET UV2_TARGET=´úÂëÄ£°å
SET CPU_CLOCK=0x00B71B00
"C:\Keil_v5\ARM\ARMCC\Bin\ArmAsm" --Via "..\..\output\startup_stm32f10x_hd._ia"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\core_cm3.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\system_stm32f10x.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\misc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\stm32f10x_gpio.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\stm32f10x_rcc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via "..\..\output\main.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmLink" --Via "..\..\Output\iSO-STM32.lnp"
"C:\Keil_v5\ARM\ARMCC\Bin\fromelf.exe" "..\..\Output\iSO-STM32.axf" --i32combined --output "..\..\Output\iSO-STM32.hex"
