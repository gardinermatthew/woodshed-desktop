export HOME=/tmp/wh WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
wineboot -i >/dev/null 2>&1; wineserver -w
C='{7A11FA4E-0001-4000-0102-030405060708}'
wine reg add "HKLM\\SOFTWARE\\ASIO\\ASIO4ALL v2" /v CLSID /d '{00000000-0000-0000-0000-000000000001}' /f; wine reg add "HKLM\\SOFTWARE\\ASIO\\Universal Audio Volt" /v CLSID /d "$C" /f
wine reg add "HKCR\\CLSID\\$C\\InprocServer32" /ve /d 'Z:\tmp\fakevolt.dll' /f; wine reg add "HKCR\\CLSID\\$C\\InprocServer32" /v ThreadingModel /d Apartment /f; wineserver -w
