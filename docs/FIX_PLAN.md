Problemas a serem resolvidos
- Quando alterno para modo game e volto para músic, o aplicativo vai para tela de validação e congela, não avança
- O processamento de áudio não é iniciado, ocorre um erro
- O processamento UDP do Open Tracker parou de funcionar, o radar não está funcionando. Devemos deixa-lo independente da pipe de audio, mesmo que o audio não funciona, o rastetamento e o radar deve funcionar, a pipe de audio apenas usa os dados coletado.
- As imagens em anexo são dos problemas de interface que estão ocorrendo na tela de config
	- ![[{BB347453-AC52-4D55-9F04-BEC4B5ED40D5} 1.png]]
	- ![[{69334EA4-0B52-4971-A68A-E085D43F9E01}.png]]
	- ![[{609F8B12-91CD-443A-8E39-1C413C84A736}.png]]
	- ![[{5F863327-C001-4981-9026-C6B510D45C11}.png]]
	- ![[{D95C3673-D284-465A-8CA7-DD64BF6EF012}.png]]
	- ![[{062D6812-FF00-41CC-84D8-A1739BF42D10} 1.png]]
	- ![[{7DC06462-686A-4A30-B00C-F02851F8C487}.png]]
	- ![[{0A834BB0-AFDF-4EA4-A674-C636B49B2FAC}.png]]
	- ![[{43501E6E-A929-43D9-9BD1-2C03DAF3E994}.png|354]]
- A imagem abaixo mostra a quebra de design e desorganização no componente radar 	
	- Atual - ![[{68D25AC6-3835-491A-83C2-A9C08D50DD25}.png]]
	- como deve ser - ![[Main Window.png]]
- Adicionar logs de debug que escreva em um arquivo .txt quando um erro ou warning ocorrer


logs de output:
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\sht.exe". Símbolos carregados.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ntdll.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\kernel32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\KernelBase.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\user32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\win32u.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\gdi32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\gdi32full.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msvcp_win.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ucrtbase.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ole32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\combase.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\rpcrt4.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\advapi32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msvcrt.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\sechost.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ws2_32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\shell32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\WinTypes.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\avrt.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Guid.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Qmld.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Cored.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\oleaut32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msvcp140d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\vcruntime140d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\vcruntime140_1d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ucrtbased.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\d3d11.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\dxgi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\D3D12.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\uxtheme.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DWrite.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msvcp140_1d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msvcp140_2d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Networkd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\mpr.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\userenv.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\authz.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\netapi32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\version.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\winmm.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\icuuc.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Não carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\icuuc.dll"
"sht.exe" (Win32): Carregado "C:\Windows\System32\powrprof.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\dnsapi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\IPHLPAPI.DLL". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\secur32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\winhttp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\sspicli.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\icuuc.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cryptbase.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\netutils.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\srvcli.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\icu.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
O thread 25108 foi fechado com o código 0 (0x0).
"sht.exe" (Win32): Carregado "C:\Windows\System32\imm32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\umpdc.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\bcryptprimitives.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\nsi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\windows.storage.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\SHCore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\shlwapi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\profapi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\platforms\qwindowsd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\setupapi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\dwmapi.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\comdlg32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\wtsapi32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\WinSxS\amd64_microsoft.windows.common-controls_6595b64144ccf1df_5.82.26100.7309_none_87ef0e2f7a2c9771\comctl32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\d3d9.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\UIAutomationCore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\crypt32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DXCore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\kernel.appcore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msctf.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\devobj.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cfgmgr32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cfgmgr32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cfgmgr32.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Não carregado "C:\Windows\System32\cfgmgr32.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\cfgmgr32.dll"
"sht.exe" (Win32): Carregado "C:\Windows\System32\wintrust.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\msasn1.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\clbcatq.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\Windows.UI.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\Windows.UI.Immersive.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\MMDevAPI.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\AudioSes.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ResourcePolicyClient.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\mswsock.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\FlexASIO.dll". Símbolos carregados.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\vcruntime140.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\msvcp140_atomic_wait.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\msvcp140.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\portaudio.dll". Símbolos carregados.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\vcruntime140_1.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\vcruntime140_1.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Não carregado "C:\Program Files\FlexASIO\x64\vcruntime140_1.dll"
"sht.exe" (Win32): Carregado "C:\Program Files\FlexASIO\x64\vcruntime140_1.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Não carregado "C:\Program Files\FlexASIO\x64\vcruntime140_1.dll"
avcore\audiocore\client\audioclient\audioclientcore.cpp(1575)\AUDIOSES.DLL!00007FFA9BCACAE4: (caller: 00007FFA9BCAC13C) ReturnHr(1) tid(5828) 887C0034 O thread 22100 foi fechado com o código 0 (0x0).
"sht.exe" (Win32): Carregado "C:\Windows\System32\Windows.Globalization.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\BCP47Langs.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\qtquick2plugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Quickd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6OpenGLd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QmlMetad.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QmlModelsd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QmlWorkerScriptd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\qtquickcontrols2plugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickControls2d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickTemplates2d.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\Windows\qtquickcontrols2windowsstyleplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\Basic\qtquickcontrols2basicstyleplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickControls2Basicd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\Fusion\qtquickcontrols2fusionstyleplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickControls2Fusiond.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Layouts\qquicklayoutsplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickLayoutsd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\Qt\labs\platform\labsplatformplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6LabsPlatformd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Widgetsd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\NativeStyle\qtquickcontrols2nativestyleplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Templates\qtquicktemplates2plugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\impl\qtquickcontrols2implplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickControls2Impld.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Window\quickwindowplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Controls\Windows\impl\qtquickcontrols2windowsstyleimplplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickControls2WindowsStyleImpld.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\qml\QtQuick\Effects\effectsplugind.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6QuickEffectsd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
qrc:/SHT/src/ui/qml/SetupWizard.qml:333:29: QML QQuickRectangle*: The current style does not support customization of this control (property: "background" item: QQuickRectangle_QML_17(0x1e99a551bc0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:303:29: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a551ce0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:261:37: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a551f20, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:236:37: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a552820, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:835:25: QML QQuickRectangle*: The current style does not support customization of this control (property: "background" item: QQuickRectangle_QML_76(0x1e99a552040, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:793:40: QML QQuickRectangle: The current style does not support customization of this control (property: "indicator" item: QQuickRectangle(0x1e99a5524c0, parent=0x0, geometry=0,0 40x22)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:762:40: QML QQuickRectangle: The current style does not support customization of this control (property: "indicator" item: QQuickRectangle(0x1e99a552280, parent=0x0, geometry=0,0 40x22)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:735:40: QML QQuickRectangle: The current style does not support customization of this control (property: "indicator" item: QQuickRectangle(0x1e99a551500, parent=0x0, geometry=0,0 40x22)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:695:37: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a5512c0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:522:46: QML QQuickPre64TextInput: The current style does not support customization of this control (property: "contentItem" item: QQuickPre64TextInput(0x1e99a562770, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:499:46: QML QQuickPre64TextInput: The current style does not support customization of this control (property: "contentItem" item: QQuickPre64TextInput(0x1e99a5628a0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:453:37: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a550c00, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:400:41: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a551620, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomTextField.qml:17:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a552700, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomTextField.qml:17:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a550d20, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomTextField.qml:17:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a550f60, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:244:42: QML QQuickPre64TextInput: The current style does not support customization of this control (property: "contentItem" item: QQuickPre64TextInput(0x1e99a561df0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:11:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a6069c0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:11:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a606300, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:11:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a6071a0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:11:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e99a605580, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:71:9: TypeError: Cannot read property 'y' of null
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:70:9: TypeError: Cannot read property 'x' of null
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:71:9: TypeError: Cannot read property 'y' of null
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:70:9: TypeError: Cannot read property 'x' of null
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\imageformats\qgifd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\imageformats\qicod.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\imageformats\qjpegd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\imageformats\qsvgd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Users\igorg\OneDrive\Documents\workspace\sht\out\build\x64-Debug\Qt6Svgd.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvldumdx.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cryptnet.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\wldp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\drvstore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\imagehlp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\cryptsp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\rsaenh.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\bcrypt.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvgpucomp64.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\NvMemMapStoragex.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvd3dumx.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
O thread 23340 foi fechado com o código 0 (0x0).
"sht.exe" (Win32): Carregado "C:\Windows\System32\directxdatabasehelper.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Não carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvd3dumx.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvgpucomp64.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\NvMemMapStoragex.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\drvstore.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\wldp.dll"
"sht.exe" (Win32): Não carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvldumdx.dll"
"sht.exe" (Win32): Carregado "C:\Windows\System32\DataExchange.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\twinapi.appcore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
qrc:/SHT/src/ui/qml/SetupWizard.qml:340:30: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99a94ac00, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:308:30: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99a94b1f0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:271:38: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99a94d6c0, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/SetupWizard.qml:243:38: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99a949a30, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:844:26: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99abc6c70, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:803:41: QML QQuickItem: The current style does not support customization of this control (property: "background" item: QQuickItem(0x1e9b43db500, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:772:41: QML QQuickItem: The current style does not support customization of this control (property: "background" item: QQuickItem(0x1e9b43dbbc0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:745:41: QML QQuickItem: The current style does not support customization of this control (property: "background" item: QQuickItem(0x1e9b43dc040, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:702:38: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99abc35d0, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:530:45: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e9b43dbe00, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:507:45: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e9b43dac00, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:460:38: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99abc4b30, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomSlider.qml:31:13: QML QQuickRectangle*: The current style does not support customization of this control (property: "handle" item: QQuickRectangle_QML_66(0x1e9b43dad20, parent=0x0, geometry=0,0 20x20)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomSlider.qml:14:17: QML QQuickRectangle: The current style does not support customization of this control (property: "background" item: QQuickRectangle(0x1e9b43dc280, parent=0x0, geometry=0,0 0x4)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:407:42: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99abc41b0, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:266:42: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e99abc6b40, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:244:42: QML QQuickPre64TextInput: Binding loop detected for property "text":
qrc:/SHT/src/ui/qml/ConfigWindow.qml:245:33
qrc:/SHT/src/ui/qml/ConfigWindow.qml:200:42: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b4595af0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/ConfigWindow.qml:174:42: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b45953d0, parent=0x0, geometry=0,0 0x0)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:26:16: QML Canvas: The current style does not support customization of this control (property: "indicator" item: QQuickCanvasItem(0x1e9b459cf70, parent=0x0, geometry=0,0 12x8)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:18:18: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b4595c20, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:26:16: QML Canvas: The current style does not support customization of this control (property: "indicator" item: QQuickCanvasItem(0x1e9b459df30, parent=0x0, geometry=0,0 12x8)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:18:18: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b4595fb0, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:26:16: QML Canvas: The current style does not support customization of this control (property: "indicator" item: QQuickCanvasItem(0x1e9b459e710, parent=0x0, geometry=0,0 12x8)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:18:18: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b4597d60, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:26:16: QML Canvas: The current style does not support customization of this control (property: "indicator" item: QQuickCanvasItem(0x1e9b459ce50, parent=0x0, geometry=0,0 12x8)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
qrc:/SHT/src/ui/qml/components/CustomComboBox.qml:18:18: QML QQuickText: The current style does not support customization of this control (property: "contentItem" item: QQuickText(0x1e9b45966d0, parent=0x0, geometry=0,0 0x0 ⏿)). Please customize a non-native style (such as Basic, Fusion, Material, etc). For more information, see: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html#customization-reference
"sht.exe" (Win32): Carregado "C:\Windows\System32\TextInputFramework.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\CoreMessaging.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\CoreUIComponents.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
qrc:/SHT/src/ui/qml/ConfigWindow.qml:401: ReferenceError: hovered is not defined
qrc:/SHT/src/ui/qml/ConfigWindow.qml:228: ReferenceError: hovered is not defined
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:13: TypeError: Cannot call method 'hasOwnProperty' of null
qrc:/qt-project.org/imports/QtQuick/Controls/Windows/SpinBox.qml:13: TypeError: Cannot call method 'hasOwnProperty' of null
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvldumdx.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\wldp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\drvstore.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvgpucomp64.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\NvMemMapStoragex.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvwgf2umx.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
O thread 14640 foi fechado com o código 0 (0x0).
"sht.exe" (Win32): Carregado "C:\Windows\System32\nvspcap64.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\ntmarta.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\DriverStore\FileRepository\nv_dispi.inf_amd64_adc55ecfca814224\nvppex.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\dcomp.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
"sht.exe" (Win32): Carregado "C:\Windows\System32\Microsoft.Internal.WarpPal.dll". Carregamento do símbolo desabilitado pela configuração de inclusão/exclusão.
avcore\audiocore\client\audioclient\audioclientcore.cpp(1575)\AUDIOSES.DLL!00007FFA9BCACAE4: (caller: 00007FFA9BCAC13C) ReturnHr(2) tid(5828) 887C0034 O thread 16628 foi fechado com o código 0 (0x0).
avcore\audiocore\client\audioclient\audioclientcore.cpp(1575)\AUDIOSES.DLL!00007FFA9BCACAE4: (caller: 00007FFA9BCAC13C) ReturnHr(3) tid(5828) 887C0034 O thread 25140 foi fechado com o código 0 (0x0).
avcore\audiocore\client\audioclient\audioclientcore.cpp(1575)\AUDIOSES.DLL!00007FFA9BCACAE4: (caller: 00007FFA9BCAC13C) ReturnHr(4) tid(5828) 887C0034 O thread 8436 foi fechado com o código 0 (0x0).
avcore\audiocore\client\audioclient\audioclientcore.cpp(1575)\AUDIOSES.DLL!00007FFA9BCACAE4: (caller: 00007FFA9BCAC13C) ReturnHr(5) tid(5828) 887C0034 O thread 22164 foi fechado com o código 0 (0x0).
O programa "[24552] sht.exe" foi fechado com o código 0 (0x0).