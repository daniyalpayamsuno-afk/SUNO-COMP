# SUNO COMP · SOLAR 0.1.0

D.A PRODUCTION • پروژهٔ سورس برای ساخت و ارزیابی. تصویر Graphics/Solar-reference.png طرح انتخابی است. کنترل‌ها و نمایشگر در کد از لایه‌های جدا ساخته می‌شوند. تطابق بصری نهایی باید در میزبان بررسی شود.

## ساخت بدون نصب ابزار توسعه

۱. ZIP را استخراج کنید. کل محتویات، شامل پوشهٔ مخفی .github، را در ریشهٔ مخزن GitHub قرار دهید. CMakeLists.txt باید کنار README.md باشد. انتقال خود ZIP به مخزن باعث اجرای بیلد نمی‌شود.

۲. پس از Push به Actions → Build SUNO COMP بروید. اجرای دستی از Run workflow هم ممکن است. فرایند ساخت به دسترسی اینترنت برای دریافت JUCE نیاز دارد. تست‌های مستقل روی هر دو سیستم در جریان ساخت اجرا می‌شوند.

۳. پس از موفقیت، در Artifacts خروجی‌های زیر را دریافت کنید.

- Windows x64 VST3 — پوشهٔ کامل SUNO COMP.vst3 را در C:\Program Files\Common Files\VST3 قرار دهید.
- macOS Universal AU — زیپ داخلی را هم استخراج کنید. SUNO COMP.component را در ~/Library/Audio/Plug-Ins/Components قرار دهید. بیلد برای Apple Silicon و Intel تنظیم شده و امضای محلی دارد. notarization انجام نمی‌شود.

در میزبان پلاگین‌ها را مجدداً اسکن کنید. قبل از انتشار عمومی، مجوز JUCE، حقوق نام محصول و امضای توزیع را بررسی کنید.

## اولین تست شنیداری

با مانیتورینگ کم شروع کنید. بخشی از یک وکال با پیک حدود منفی ۶ دسی‌بل را لوپ کنید. حالت Transparent، آستانهٔ منفی ۲۴، نسبت ۴ به ۱، Attack برابر ۱۲ و Release برابر ۱۲۰ میلی‌ثانیه را انتخاب کنید. Mix را صددرصد، Makeup را صفر و Auto Gain و Delta را خاموش بگذارید. Bypass را مقایسه کنید. سپس Delta را روشن کنید تا اختلاف ورودی و خروجی را بشنوید. اگر آستانه بالاتر از سطح لاین باشد اثر کمی خواهید شنید.

- کشیدن عمودی ناب برای تغییر مقدار، Shift برای حرکت دقیق و راست‌کلیک برای بازگشت به مقدار اولیه است.
- چرخ‌دنده پنل Knee، Transient و Auto Time را باز می‌کند. کنترل دستی Attack یا Release زمان‌بندی خودکار را خاموش می‌کند. منوی سه‌خطی سه پریست و بازنشانی دارد. انتخاب پریست تنظیمات فعلی را جایگزین می‌کند.
- نمودار شش ثانیهٔ اخیر را با گام ده میلی‌ثانیه نشان می‌دهد. موج خاکستری ورودی و موج نارنجی خروجی شنیدنی است. ارتفاع موج با ریشهٔ دوم پیک نمایش داده می‌شود. خط سفید بزرگی تغییر گین شاخهٔ پردازش قبل از جبران و Mix است. علامت عدد بالای نمودار جهت تغییر را نشان می‌دهد. هنگام Bypass هم تحلیل ادامه دارد.
- Transparent ترکیب Peak و RMS است. Punch به پیک وزن بیشتری می‌دهد و حمله را کندتر می‌کند. Smooth بیشتر از RMS استفاده می‌کند. Glue رهاسازی طولانی‌تری دارد. Recover بالای آستانه تا ۶ دسی‌بل گسترش داینامیک می‌دهد. اطلاعات حذف‌شده در کلیپ یا لیمیت قابل بازسازی تضمینی نیست.
- Auto Gain بر اساس نسبت انرژی و با سقف مثبت یا منفی ۹ دسی‌بل کار می‌کند. این الگوریتم متر LUFS نیست. Makeup جداگانه اضافه می‌شود. لیمیتر خروجی وجود ندارد. برای Transient مثبت، Recover و Makeup فضای پیک کافی در نظر بگیرید.

## LISTEN

نوع لاین و حالت را انتخاب کنید، LISTEN را بزنید و شش ثانیه صدای نماینده پخش کنید. الگوریتم از ۱۲۰ پنجرهٔ ۵۰ میلی‌ثانیه‌ای، صدک‌های RMS و نسبت پیک به RMS استفاده می‌کند. در سکوت یا تغییرات ناکافی ممکن است پیشنهادی ندهد. اگر میزبان هنگام توقف ارسال صدا را قطع کند، شمارنده تا شروع پخش منتظر می‌ماند.

APPLY چهار پارامتر Threshold، Ratio، Attack و Release را جایگزین و Auto Time را خاموش می‌کند. CLOSE پیشنهاد را کنار می‌گذارد. STOP تحلیل را متوقف می‌کند. انتخاب حالت یا نوع لاین از منو، تحلیل جاری را لغو می‌کند. تحلیل محلی است و از مدل یادگیری ماشین استفاده نمی‌کند. روی استم‌های واقعی شما کالیبره نشده است.

## Source and checks

- Source/Compressor.h — linked mono/stereo DSP, double internal precision and analysis with fixed storage.
- Source/Plugin.cpp — JUCE wrapper, host automation, XML state, 32/64-bit audio and atomic display history.
- Source/Editor.inc — resizable GUI, live graph, menus and parameter gestures.
- Graphics/Assets — independent PNG layers embedded at build time. Graphics/Source/solar.py regenerates the artwork on Windows using Python, NumPy, Pillow and Arial Bold Italic. The reference PNG is excluded from the binary. Text, graph lines, grid and moving control positions are drawn at runtime.
- Tests/Engine.cpp — standalone C++20 tests. Tests/local-results.txt records the local Windows run. See .github/workflows/build.yml for full platform commands.

```sh
cmake -S . -B out -DTESTS_ONLY=ON
cmake --build out --config Release
ctest --test-dir out -C Release --output-on-failure
```

Release checks still required: build both plugin targets, validate in hosts, verify visual scaling, session recall, parameter automation and true mono/stereo routing, test changing buffer sizes, and audition representative material. Standalone DSP tests do not validate the JUCE wrapper or the UI.
