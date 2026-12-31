# JARMIN 4.07 — جدول وضعیت قابلیت‌ها (نسخهٔ LAB، بدون فلش)

> به‌روزرسانی بازبینی: گزارش کامل رفع یافته‌های حسابرسی و شواهد CI/میزبان در
> `docs/Jarmin-407-Audit-Remediation-Report.md` و روش کمینهٔ آزمون غیرمخرب
> سخت‌افزار در `docs/Jarmin-Physical-Verification-Plan-FA.md` ثبت شده است.
> این جدول سابقهٔ ارزیابی اولیه است؛ برای وضعیت فعلی، جدول‌های گزارش
> رفع‌یافته‌ها و `docs/Jarmin-RHB-CarPlay-E2E-FA.md` (۱۰ مرحله، شاهد فیزیکی
> ۰/۱۰) مبنا هستند. هیچ خروجی فعلی «آمادهٔ نصب» اعلام نشده و خروجی انتشار
> فقط `LAB BUILD` است.

مبنا: آخرین اسنپ‌شات پروژه در این مخزن (TX-Event) به‌همراه اسنپ‌شات جدیدتر `pending-ack` که در `archive/complete-handoff/part-24.txt` ذخیره شده است. تنها فایل‌های متنی در دسترس‌اند (`archive/Jarmin-407-Code.txt` و `archive/complete-handoff/*.txt`)؛ بنابراین داخل این محیط **کامپایل، اجرا و شبیه‌سازی انجام نشده است** و همهٔ موارد «آزمون میزبان» و «شبیه‌ساز» نقل‌قول از گزارش‌های خود پروژه‌اند، نه اجرای تازه.

## ۱. اختلاف نسخهٔ واقعی و هدف

- نسخهٔ گزارش‌شده روی دستگاه: `radio_application=50.01.01`، `garmin_version=5.11`، `hwid=1420`.
- هدف توسعه: Garmin `4.07` (منطقهٔ Garmin از ISO `50.00.07`). install نشده.
- شمارهٔ برنامهٔ رادیو از Garmin جداست. `build_radio.sh`/`check.sh` دو تصویر CPU0 را با `JR_CPU0=50.01.01` و `50.00.07` جداگانه تست می‌کنند ولی هیچ آدرسی بینشان جابه‌جا نمی‌شود.
- در `radio/pnd_session.c` و `radio/pnd407.c` هیچ آدرس نسخه‌ای نیست؛ در مقابل `radio/pnd_receiver.c` و `radio/pnd_register.c` آدرس‌های 4.07 به‌صورت ثابت دارند (`0x81b94b40`, `0x81b9307c`, `0x80566805`, ...) که فقط برای 4.07 اعتبار دارند و باید در بازبینی باینری تأیید شوند.

## ۲. جدول قابلیت‌ها

| قابلیت | فایل و تابع | شواهد واقعی | بخش مدل‌شده | مانع بعدی | تست پذیرش |
|---|---|---|---|---|---|
| انتخاب دستی پورت جلو با دکمهٔ USB | `radio/early_usb.c`: `jr_usb_button_pressed`, `jr_manual_front_changed`, `jr_front_service`, `jr_manual_return_stock` | تست میزبان `test/early_usb.c`: faceplate-only، reconnect، duplicate event، timeout، cleanup، عدم بازگشت به داشبورد | رویداد فیزیکی USB، خود UI، مالکیت پورت OEM و timer | پیدا کردن handler واقعی منبع دکمهٔ USB در CPU0 و اتصال `jr_front_service` به worker سریال واقعی | تست میزبان `test/early_usb.c` + روی برد: فشار دکمه NAV در حین اتصال و قطع/وصل مجدد |
| probe و مناظرهٔ فرانت (front) | `radio/early_usb.c`: `jr_radio_enumerated`, `jr_radio_front_changed`؛ `usb/front_probe.c` | تست `front_bind.c`؛ PING/PONG «fixture» | peer رویداد و proxy به‌صورت فراخوانی C محلی | اثبات فراخوانی OEM؛ انتخاب واقعی interface | تست میزبان؛ وضعیت `JR_FRONT_NEGOTIATE` فقط وقتی پاسخ معتبر آمد |
| بایندینگ رابط Apple | `radio/front_bind.c`: `jr_bind_front`, `jr_retire_front` | تست `test/front_bind.c` با پروفایل مصنوعی `05:ac:12a8` | device/config/claim/release و endpointها mock | provider باید اتصال پین‌شدهٔ فرانت، interface فعال و کالبک‌های زنده را بدهد؛ مالکیت واقعی پورت اثبات نشده | تست میزبان + روی برد: `jr_bind_front` پس از NEGOTIATE |
| مجوز/احراز هویت Apple | — | هیچ؛ `README` صریح می‌گوید سازگاری با احراز هویت مجاز Apple اثبات نشده | کل نشست CarPlay | مسیر واقعی iAP2/NCM و handshake اپل؛ کلید/گواهی شخصی درخواست نشود | فقط با اندازه‌گیری روی دستگاه و iPhone |
| کانال bulk و مسیر READ/WRITE/IRQ | `radio/radio_io_dispatch.c`: `jr_dispatch`؛ `radio/front_bind.c` (endpointها)؛ `usb/usb_session.c` | تست `test/front_bind.c` و `radio_io_test.c` | transfer واقعی USB | provider واقعی bulk روی endpointهای انتخاب‌شده | تست میزبان + روی برد |
| interrupt IN فرانت | `radio/front_bind.c`: `jr_interrupt_read` (indirect از `front_bind.h`) | `test/front_bind.c` (synthetic notifications) | polling، تفسیر notification، OEM provider | اثبات endpoint و packet واقعی در descriptor، اتصال به OEM driver | تست میزبان |
| کانال رادیو CPU0 ↔ Garmin | `radio/pipe_bind.c`, `usb/packet_link.c`, `radio/assembly.c`, `radio/bulk.c` | گزارش `arm_chain.py` (part-26/result-chain): 577 بایت در هر جهت برای هر دو CPU0؛ 512 بایت bulk در ۳ فریم سریال | کارگردانی ROM، malloc، copy، semaphore، RPC پایین‌تر، درخت فراخوان | اتصال واقعی دو خروجی `radio-407-LAB.o` و `receiver-407-usb.LAB.elf` روی برد؛ محل نصب | `test/arm_chain.py` و `test/pipe_events.py` برای هر دو CPU0 |
| شبیه‌سازی FIFO/دریافت SH | `radio/bulk.c`, `radio/assembly.c` | تست میزبان: `test/bulk_faults.c`, `test/assembly.c` | کارگردانی DMA/IRQ در `test/dma.c` | مسیر واقعی SH-2A (`sh-elf-gcc -m2a-nofpu -mb` تأیید برد نیاز دارد) | تست میزبان + cross-build `build_radio.sh` |
| جابه‌جایی نقش USB (`dual_role`) | `usb/r8_role.c`, `usb/dual_role.c`, `usb/wired_worker.c` | تست میزبان `test/r8.c`, `test/wired_events.c`: faceplate-only به داشبورد برنمی‌گردد | کنترلر R8 و رویدادهای اتصال | مالکیت real controller و نقشهٔ پورت | تست میزبان + روی برد |
| گیرندهٔ ARM و FIFO شش‌تایی | `radio/pnd_receiver.c`: `jr_enqueue407`, `jr_notify407`, `jr_forward407`, `jr_receive407`, `jr_take407`, `jr_credit407`, `jr_bind407`, `jr_space407`؛ `radio/pnd_receiver.h` (`JR_RX_DEPTH=6`, `sizeof(struct jr_receiver)=3848`) | 72 payload، 6 slot، 12 wrap؛ 9 rx_retired در هر گزارش | RAM، heap (`0x8028a0fc`/`0x8028a1bc`)، pop/drop wrapper (`0x8056696c`)، handleها | اثبات فضای ۴۰۹۶ بایتی روی دستگاه؛ صحت آدرس‌ها روی باینری واقعی 4.07 | `test/pnd_queue407.py`, `test/register407.py`, `test/retire407.py`, `test/heap407.py`, `test/event_rx407.py` |
| توکن/کارفرمای CPU0 برای پورت PND | `radio/pnd_claim.c`: `jr_claim_start/submit/complete/release`؛ `radio/pnd_admit.c`: `jr_admit`؛ `radio/pnd_manager.c`: `jr_pnd_manager` | تست‌های میزبان؛ چهار thread: 4000 تلاش، 1000 claim/return | کارگردان صف 4100، controller regs، IRQ | provider واقعی برای verify نقشهٔ حافظه و هم‌زمانی؛ منطق `hub_mask` رد می‌کند | تست میزبان `claim_threads.c` + `admit407.py` |
| نشست CPU0 ↔ PND (READ/WRITE/IRQ/ACK) | `radio/pnd_session.c`: `jr_pnd_begin`, `jr_pnd_confirm`, `jr_pnd_forward`, `jr_pnd_take_write`, `jr_pnd_written`, `jr_pnd_forward_done`, `jr_pnd_interrupt`, `jr_pnd_credit`, `jr_pnd_stop` | تست‌های `ack_pending.c`, `pnd_queue407.py`, `pnd_link407.py`؛ `PND_ACKED` برای ACK زودرس | `jr_oem_irq_read` (صف 4107، DMA/FIFO مدل‌شده)، drain/confirm_idle | callback مرتب‌سازی واقعی؛ ارسال ACK زودرس هنگام `PND_OUT` در TX-Event با `latest` تست نشده (فقط در `pending-ack`) | `test/ack_pending.c` + تست‌های ARM |
| ثبت USB روی Garmin 4.07 | `radio/pnd_register.c`: `jr_register407`, `jr_recover407`, `jr_recovered407`, `jr_start407` (ARM) | ۸/۹ حالت recovery؛ گزارش `registration407.json` | جدول‌های client/port، stop_usb | آدرس‌ها و layout جدول‌ها باید با باینری واقعی تطبیق داده شوند؛ boot hook نصب نشده | `test/register407.py` |
| ارسال TX روی ARM | `radio/pnd_receiver.c`: `jr_send407`, `jr_flush407`, `publish407`, `jr_enable_tx407` | تست TX: مالکیت صف خالی، `0x802013f4`، `0x8055d1f8`/`0x8055d15c`، ZLP مرز 512 | heap، TX mutex (`0x81b932cc`)، رویداد `0x400` | اثبات ترتیب واقعی callback و زمان‌بندی؛ `integrated-provider.LAB.o` با SHA `1293203e...` | `test/verify_scheduler407.py`, `test/ack407.py` |
| UART/SCIF5 و RPC | `radio/oem_irq.c`, `usb/radio_io_app.c`, `usb/radio_decode.c`, `usb/radio_receive.c` | `link-budget.json`: ~11520 B/s خام ≈ 80.25 kbps مفید (فرض 115200 8N1) | کپی حافظه و VM | برای ویدئو قابل اتکا نیست؛ throughput واقعی و latency باید جدا اندازه‌گیری شود | `test/uart407.py`, `test/line_rate.py` |
| مسیر PND داخلی (Garmin به‌عنوان device `091e:0003`) | `radio/pnd407.c`: `jr_pnd_reply`, `jr_pnd_accept`, `jr_pnd_request`؛ `usb/start407.c` | مدل حالت صفر، OUT 01 / IN 83 / IRQ 82 | آدرس دستگاه، حالت، کانال‌ها در آزمایش تأمین می‌شود | این مسیر به‌تنهایی اتصال واقعی iPhone تا نمایشگر را ثابت نمی‌کند | تست میزبان + اتصال ARM/SH |
| راه‌اندازی ARM (`jr_start407`) | `usb/start407.c`: `jr_start407` | بررسی جداکننده‌ها: `j407_ready`, `rhb_prepare_runtime`, `jr_front_open`؛ صفر = موفق | scheduler، entropy، heap، tasks/allocator | heap ≥ 4096 و تراز 16؛ صفر روی برد اثبات نشده؛ خطاهای منفی باید در محل بازگشت خوانده شوند | `test/boot407.py`, `test/register407.py` |
| بازگشت کنترل به OEM | `radio/early_usb.c`: `jr_manual_return_stock`؛ `usb/radio_autostart.c` | تست‌های میزبان فقط | resume/drain stub در `test/early_usb.c` | driver واقعی برای drain/resume؛ recovery بعد از boot نامعلوم | تست میزبان + روی برد |
| تقدم دوربین عقب | — | هیچ تست یا کد مرتبطی در این اسنپ‌شات وجود ندارد | — | باید در سطح UI/مسیر فرانت CPU0 اثبات شود؛ همهٔ حالت‌ها (خطا، قطع آیفون، خرابی برنامه) | آزمون روی برد؛ هیچ LAB را نصب‌پذیر اعلام نکن |
| صوت، میکروفون، بلوتوث فابریک | — | هیچ؛ در اسنپ‌شات کد صوتی نیست | — | مسیر صوت CarPlay و حفظ بلوتوث فابریک باید طراحی و اندازه‌گیری شود | اندازه‌گیری جدا از ویدئو/latency/throughput |
| ACM/CarPlay | — | هیچ؛ `net_contract.h` فقط قرارداد است | — | نشست واقعی CarPlay و احراز هویت اثبات نشده | روی برد با iPhone 14 Pro |

## ۳. زنجیرهٔ USB خارجی → رادیو → PND

1. **iPhone → کانکتور فرانت (داشبورد):** `jr_radio_front_changed` / `jr_manual_front_changed` رویداد اتصال را روی worker سریال می‌گیرد؛ `read_ep0` توصیفگر device را می‌خواند؛ `probe` پاسخ `JR_FRONT_NEGOTIATE` می‌دهد. فراخواننده: worker رادیو (OEM). مالک بافر: provider که snapshot را پین می‌کند.
2. **NEGOTIATE → `jr_bind_front`:** lease تازه از `jarmin_phone_port` ساخته می‌شود. مالک بافر: provider (configuration و ctx). `jr_bind_front` فقط slot=1 را پر می‌کند.
3. **`jr_dispatch` (روی هر درخواست):** caller: `jr_packet_serve` یا `front_bind` carrier. بافر خروجی: `out` متعلق به caller با `cap`؛ `l->port.ctx` مالک endpoint.
4. **CPU0 ↔ Garmin:** `jr_packet_exchange` / `jr_packet_serve` با `struct jr_link` — `scratch` مالک link است؛ generation در link. caller: CPU0 send proxy / Garmin `remote_worker`.
5. **Garmin ARM:** `jr_pnd_accept` روی `pnd407-arm.elf`؛ `jr_enqueue407` (push به صف 0x81b9307c) ← مالک بافر `r->pinned` تا `drop`؛ `jr_receive407` pop و drop؛ `jr_take407` کپی به `out` (مالک: caller) و آزادسازی بعدی از FIFO؛ `publish407` صف TX (0x81b93098) را خالی و اختصاصی فرض می‌کند.
6. **CPU0 ← PND:** `jr_pnd_forward` (bulk 0x4311) و `jr_pnd_interrupt` (IRQ 0x8382) هر دو output را در `out` می‌نویسند و `s->pending` را ست می‌کنند؛ `jr_pnd_written` / `jr_pnd_forward_done` فقط با `bytes==pending && drained==1` صف را برمی‌گردانند. `jr_pnd_take_write` مسیر WRITE به phone و ACK 36 بایتی را می‌پذیرد.

## ۴. مقایسهٔ صریح UART و PND

- **UART/SCIF5:** نرخ ~80 kbps مفید؛ برای ویدئوی CarPlay کافی نیست. مسیر: `rpc_send.c`, `radio_io_app.c`, `oem_irq.c`؛ فقط PLC/RPC و فرامین کم‌حجم.
- **PND داخلی USB (`091e:0003`):** بسته‌های 20..532 بایتی از طریق `jr_pnd_request` / `jr_pnd_accept` با ID آزمایشی `0x4a52` و صف 0x81b9307c/0x81b93098. این کانال فعلاً فقط با مدل‌سازی به هم وصل شده، نه روی برد.
- این دو مسیر نباید قاطی شوند: `JR_PND_TEST_ID=0x4a52` و envelope 12 بایتی یک قرارداد آزمایشی است، نه پروتکل CarPlay.

## ۵. اولین محل‌هایی که فقط harness نقش سخت‌افزار یا caller را بازی می‌کند

- `usb/start407.c` → `j407_register_profile` / `j407_ready` / `rhb_prepare_runtime`: در `test/arm_chain.py` این‌ها از طریق `virtual_services.py` شبیه‌سازی می‌شوند (thread_id, lock, entropy, clock, admit). هنوز هیچ فراخوانِ واقعی‌ای این‌ها را صدا نمی‌زند.
- `radio/pnd_receiver.c` → `r->lookup`, `r->pop`, `r->resolve`, `r->drop`: در `test/pnd_queue407.py` این کالبک‌ها از Python تزریق می‌شوند؛ هاندل (`r->handle`) و آدرس‌های `0x80566805`/`0x8028a471`/`0x801b0231`/`0x801b0141`/`0x8029578b`/`0x802013f5` در `publish407` آدرس‌های ثابت 4.07 هستند و حافظهٔ heap ورای آن‌ها مدل شده.
- `radio/oem_irq.c` → `p->receive` و `p->dma.prepare/reclaim` و `p->confirm_idle`: در `test/oem_irq.c` و `test/dma.c` تزریق می‌شوند.
- `radio/pnd_claim.c` → `c->io` (صف 4100/264/272) در `test/claim407.py` مدل شده؛ `jr_pnd_manager` هم از provider خواندن رجیستر می‌خواهد که در تست مصنوعی است.

**اولین مانع قابل حل:** در کد، `jr_start407` در `usb/start407.c` تنها جایی است که یک زنجیرهٔ کامل از «ورودی صفر» تا «آماده» را می‌سازد ولی هیچ فراخوان واقعی روی دستگاه ندارد؛ همه‌اش از `virtual_services.py` تغذیه می‌شود (جدول `j407_services`، `j407_native_profile`، `jr_boot407`). برای گام بعدی روی برد، این تصویر باید مشخص کند چه کسی `jr_start407` را صدا می‌زند و از کدام آدرس حافظهٔ ۴۰۹۶+ بایتی heap را می‌آورد.

## ۶. دسته‌بندی وضعیت

- **کد موجود:** همهٔ فایل‌های `radio/`, `usb/` و تست‌های `test/` در این مخزن (به‌صورت متن، بدون آبجکت‌های کامپایل‌شده).
- **کامپایل:** در این محیط انجام نشد؛ در انتقال قبلی نیز `check.sh` و `cross-build` اجرا نشده بودند. برای بازسازی به `sh-elf-gcc` (SH-2A big-endian با `-m2a-nofpu -mb`) برای سمت رادیو، `arm-none-eabi-gcc` (Cortex-A8 Thumb) برای سمت Garmin، و Python + Capstone + Unicorn برای تست‌های شبیه‌ساز نیاز است.
- **آزمون میزبان:** گزارش‌های قبلی PASS دارند (`verification/host.log`، `test/512-results.txt`، `ack-host.log`)؛ تازه اجرا نشد.
- **شبیه‌ساز:** Unicorn reports قدیمی (`clean-start407.json`, `shared-queue.json`) برقرارند؛ `verify_scheduler407.py` روی همان JSONها PASS می‌دهد.
- **تأیید سخت‌افزاری:** هیچ. تست روی برد، iPhone، CarPlay، دوربین، بلوتوث، صوت انجام نشده. فایل‌های LAB قابل نصب اعلام نمی‌شوند.

## ۷. کاری که در این دور انجام شد

- جدول قابلیت‌ها، مقایسهٔ نسخه‌ها و زنجیرهٔ USB (همین سند) از روی متن‌های موجود تهیه شد.
- پچ بازسازی‌شدهٔ `pending-ack` در `patches/pending-ack.patch` ذخیره شد. این پچ تغییرات سه فایل را در بر می‌گیرد: `radio/pnd_session.c` (افزودن حالت `PND_ACKED=7`، رد ACK با generation ناسازگار با `-1` بدون خراب‌کردن session، پذیرش `done==sequence` مقدماتی در `jr_pnd_credit` و commit آن در `jr_pnd_forward_done`)، `test-host.sh` (ساخت و اجرای `ack_pending`) و فایل جدید `test/ack_pending.c` (کپی از `archive/complete-handoff/part-26.txt`).
- این پچ روی شاخهٔ `main` اعمال نشده چون درخت واقعی `latest/` در آن نیست (فقط متن آرشیو است). شاخهٔ ریموت `origin/tx-event-source` (کامیت `ddbfa05`) همین اسنپ‌شات را به‌صورت فایل‌های واقعی زیر `latest/` دارد؛ پچ با `patch -p1 < ../patches/pending-ack.patch` از داخل `latest/` (یا از ریشهٔ آن شاخه با `patch -p1` با مسیرهای متناظر) اعمال می‌شود.

## ۸. گام بعدی پیشنهادی

۱. اعمال `patches/pending-ack.patch` روی `radio/pnd_session.c`، `test-host.sh` و افزودن `test/ack_pending.c` در شاخه‌ای که درخت واقعی `latest/` را دارد (`tx-event-source`).
۲. سپس روی برد/شبیه‌ساز: تعیین فراخوان واقعی `jr_start407` و منبع heap 4096+ بایتی و آدرس‌های 4.07.
۳. اثبات مسیر دوربین عقب در سطح فرانت و بازگشت به OEM قبل از هر تلاش CarPlay.
۴. اجرای دوبارهٔ `sh test-host.sh` و `python3 -B test/verify_scheduler407.py` در محیطی که `cc` و `arm-none-eabi`/`sh-elf` دارد، چون در این محیط قابل اجرا نبود.
