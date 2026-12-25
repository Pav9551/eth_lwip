# eth_lwip
STM32F407_UDP
$udp.Client.ReceiveTimeout = 3000
$remote = [System.Net.IPEndPoint]::new([System.Net.IPAddress]::Any, 0)
$response = $udp.Receive([ref]$remote)
[Text.Encoding]::UTF8.GetString($response)