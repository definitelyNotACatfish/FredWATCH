<?php
// GET Variablen
$ain = $_GET["ain"];
$var = $_GET["param"];
function mediaswitch($ain, $var)
{
    if ($ain == "tv"):
        $mIP = "192.168.178.76";
    elseif ($ain == "bd"):
        $mIP = "192.168.178.11";
    else:
        echo "ERROR";
    endif;
    $myIP = "192.168.178.58";
    $myMAC = "8C-89-A5-0F-8D-63";
    $appString = "iphone..iapp.samsung";
    $remoteName = "SmartHome";
    $sock = socket_create(AF_INET, SOCK_STREAM, getprotobyname('tcp'));
    $result = socket_connect($sock, $mIP, '55000');
    if ($result === false) {
        die("Could not create socket: \n");
    }
    $myIPEncoded = base64_encode($myIP);
    $myMACEncoded = base64_encode($myMAC);
    $messagePart1 = chr(0x64) . chr(0x00) . chr(strlen($myIPEncoded)) . chr(0x00) . $myIPEncoded . chr(strlen($myMACEncoded)) . chr(0x00) . $myMACEncoded . chr(strlen(base64_encode($remoteName))) . chr(0x00) . base64_encode($remoteName);
    $part1 = chr(0x00) . chr(strlen($appString)) . chr(0x00) . $appString . chr(strlen($messagePart1)) . chr(0x00) . $messagePart1;
    socket_write($sock, $part1, strlen($part1));
    $messagePart2 = chr(0xc8) . chr(0x00);
    $part2 = chr(0x00) . chr(strlen($appString)) . chr(0x00) . $appString . chr(strlen($messagePart2)) . chr(0x00) . $messagePart2;
    socket_write($sock, $part2, strlen($part2));
    if (isset($var)) {
        $key = "KEY_" . strtoupper($var);
        $messagePart3 = chr(0x00) . chr(0x00) . chr(0x00) . chr(strlen(base64_encode($key))) . chr(0x00) . base64_encode($key);
        $part3 = chr(0x00) . chr(strlen($appString)) . chr(0x00) . $appString . chr(strlen($messagePart3)) . chr(0x00) . $messagePart3;
        socket_write($sock, $part3, strlen($part3));
    }
    socket_close($sock);
}
mediaswitch($ain, $var);
die();
?>
