# Sends toasts written the way a browser writes them: title, text, then the site
$id = '{1AC14E77-02E7-4E5D-B744-2EB1AE5198B7}\WindowsPowerShell\v1.0\powershell.exe'
[void][Windows.UI.Notifications.ToastNotificationManager, Windows.UI.Notifications, ContentType = WindowsRuntime]
[void][Windows.Data.Xml.Dom.XmlDocument, Windows.Data.Xml.Dom.XmlDocument, ContentType = WindowsRuntime]
foreach ($t in @('Test one', 'Test two')) {
  $x = New-Object Windows.Data.Xml.Dom.XmlDocument
  $x.LoadXml("<toast><visual><binding template='ToastGeneric'><text>$t</text><text>sent a message</text><text placement='attribution'>web.example.com</text></binding></visual></toast>")
  $n = [Windows.UI.Notifications.ToastNotificationManager]::CreateToastNotifier($id); "notifier: " + $n.Setting; $n.Show([Windows.UI.Notifications.ToastNotification]::new($x)); Start-Sleep 1
}
