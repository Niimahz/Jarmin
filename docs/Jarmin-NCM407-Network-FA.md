# JARMIN 4.07 — بک‌اند واقعی شبکهٔ NCM و mDNS

این سند پیاده‌سازی لایهٔ شبکهٔ NCM/mDNS را مشخص می‌کند و مرز بین تأیید میزبان/شبیه‌سازی
و آزمون فیزیکی روی آیفون/RHB را جدا می‌کند. هیچ آدرس یا قابلیت سخت‌افزاری جدیدی حدس
زده نشده و stream دستگاه از لایهٔ USB device موجود (`jr_r8_usb407_stream`) گرفته
می‌شود.

## ۱. فایل‌ها و قرارداد

- `latest/usb/ncm407.h` و `latest/usb/ncm407.c`: بک‌اند تولیدی `jr_net407_backend`
  روی `struct jr_device_stream` نقش USB device؛ شامل:
  - قالب NTB16 (NTH16/NDP16) برای TX و RX با reassembly بسته‌های جزئی USB و چند
    datagram در یک NTB؛
  - درخواست‌های کنترلی CDC NCM: `GET_NTB_PARAMETERS`، `SET_NTB_FORMAT`،
    `GET/SET_NTB_INPUT_SIZE`، `GET/SET_MAX_DATAGRAM_SIZE`، `GET/SET_CRC_MODE` و
    فیلترهای Ethernet؛
  - ساخت descriptor تابع NCM (IAD، CDC Header/Union/Ethernet/NCM، interface کنترل
    0x02/0x0D/0x01، endpoint interrupt-IN، interface داده 0x0A و bulk IN/OUT) و
    descriptor کامل configuration؛
  - Ethernet + IPv6 link-local (EUI-64 هم‌راستا با `net407`)، ICMPv6 Neighbor
    Solicitation/Advertisement، Echo Request/Reply و یادگیری neighbor از قاب‌های
    ورودی؛
  - سوکت‌های UDP با صف بسته، ذخیرهٔ آخرین فرستنده و `udp_reply` با checksum و hop
    limit مناسب mDNS؛
  - ماشین حالت حداقلی TCP سمت سرور: SYN/SYN-ACK/ACK با گزینهٔ MSS، پذیرش اتصال،
    دریافت/ارسال داده با checksum و پنجره، ACK، FIN/RST، retransmission محدود و
    بستن امن؛
  - `jr_ncm407_abort` برای قطع/OEM/دتچ: علامت‌گذاری handleها، پاک‌سازی NTB نیمه‌کاره،
    فراخوانی `wake` و برگرداندن سریع فراخوانی‌های مسدود؛ `ncm_bind` بعدی با وضعیت
    تازه شروع می‌شود و داده/سوکت کهنه باقی نمی‌ماند.
- `latest/usb/net407.h` و `latest/usb/net407.c`: افزودن `jr_net407_shutdown` برای
  توقف mDNS، بستن همهٔ handleهای TCP/UDP و صدا زدن `ncm_unbind`؛ `ncm_prepare` هم
  پیش از bind مجدد handleها و mDNS قبلی را تمیز می‌بندد.
- `latest/usb/assembly407.c`: مسیر `jr_assembly407_shutdown` از `jr_net407_shutdown`
  استفاده می‌کند تا در پایان جلسه/بازگشت OEM، mDNS و handleها بسته و رابط NCM
  آزاد شود.
- `latest/test/ncm407.c`: تست میزبان با stream و ساعت ساختگی و همتا‌ی شبیه‌سازی‌شدهٔ
  آیفون (قاب‌های Ethernet/IPv6/ICMPv6/UDP/TCP داخل NTB16).
- `latest/test/net407.c` و `latest/test/assembly407.c`: تست‌های shutdown/unbind و
  بستن handleها.
- `latest/test-host.sh`: ساخت و اجرای تست `ncm407`.

## ۲. سیم‌کشی به نقش USB device آیفون

provider پلتفرم پس از `jr_r8_usb407_init` و در اختیار داشتن stream دستگاه:

```c
struct jr_ncm407_config cfg = {
    .ctx = ctx,
    .stream = jr_r8_usb407_stream(&usb),
    .time_ms = time_ms,
    .wake = wake_blocking_io,
};
jr_ncm407_init(&ncm, &cfg);
jr_net407_init(&net, jr_ncm407_backend(&ncm));
```

`ncm_prepare` رابط منطقی NCM را با نام و MAC محلی فعال می‌کند؛ داده‌ها از طریق همان
stream bulk IN/OUT جابه‌جا می‌شوند. descriptorهای NCM با توابع
`jr_ncm407_function_descriptor`/`jr_ncm407_config_descriptor` ساخته می‌شوند و
درخواست‌های کلاس NCM با `jr_ncm407_control` پردازش می‌شوند. `wake` باید عملیات
مسدود `stream.receive` را در قطع/OEM بشکند؛ `abort`/`stop`/`close` نیز آن را صدا
می‌زنند.

## ۳. تأییدشده در میزبان/شبیه‌سازی

- `test/ncm407.c`:
  - NTB16 خروجی: امضای `NCMH`/`NCM0`، طول‌ها، DPE و padding؛
  - reassembly NTB تکه‌تکه (chunk=64) و پردازش دو datagram در یک NTB؛
  - کنترل: پارامترهای NTB، انتخاب NTB16، input size (از data و wValue)، max
    datagram، CRC mode و فیلتر Ethernet؛
  - descriptor تابع/config بایت‌به‌بایت؛
  - NS → NA، Echo Request → Echo Reply، mDNS query روی ff02::fb/UDP 5353 →
    پاسخ PTR با checksum معتبر؛
  - UDP bind/recv/reply/close، timeout، ارسال reply به آخرین فرستنده و خطای send؛
  - TCP: handshake با SYN-ACK و MSS، accept، read/write، ACK، retransmission پس از
    timeout، سقف retransmit، FIN هنگام stop، FIN همتا و بستن idempotent؛
  - abort هنگام انتظار accept (بیدارشدن زودهنگام با `wake`)، خطای stream، rebind
    بدون داده کهنه و shutdown کامل.
- `test/net407.c`: `jr_net407_shutdown` و `ncm_prepare` مجدد handleها/mDNS را
  می‌بندند و `ncm_unbind` را صدا می‌زنند؛ shutdown idempotent است.
- `test/assembly407.c`: shutdown جلسه `ncm_unbind` را انجام می‌دهد و شمارش بستن
  handleها حفظ شده است.
- build/link ARM در `build.sh` (که `usb/*.c` را freestanding کامپایل می‌کند) این
  ماژول را هم پوشش می‌دهد؛ این فقط تأیید کامپایل/لینک است.

## ۴. آنچه فقط با آیفون واقعی/RHB قابل اثبات است

1. enumeration واقعی آیفون با descriptorهای NCM ساخته‌شده و مسیر EP0 کلاس NCM در
   R8A66597؛ در لایهٔ فعلی `r8_usb407` پاسخ‌های کلاس/داده OUT باید توسط provider
   (یا گام بعدی EP0) به `jr_ncm407_control` وصل شود — این سیم‌کشی روی سخت‌افزار
   هنوز اندازه‌گیری نشده است.
2. ایجاد و دیده‌شدن واقعی interface NCM و MAC/IPv6 link-local در سمت آیفون.
3. کشف سرویس mDNS توسط iOS، پاسخ PTR/SRV/TXT/AAAA روی NCM و رفتار multicast.
4. اتصال TCP واقعی CarPlay/AllPlay، throughput، پنجره/retransmit، MSS و بستن در
   قطع کابل/OEM.
5. رفتار واقعی `VBUS`/detach/reset و `wake` روی stream دستگاه و عدم باقی‌ماندن
   داده/سوکت کهنه در چرخه‌های اتصال مجدد روی RHB.
6. زمان‌بندی/محدودیت حافظهٔ SH/ARM برای ساختار `jr_ncm407` و بافرهای آن (حدود چند
   ده کیلوبایت) روی هدف واقعی.
