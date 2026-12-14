# Linux Simulator — Phase 1

شبیه‌ساز خط فرمان لینوکس با یک فایل‌سیستم کاملاً مجازی؛ هیچ فایل یا پوشهٔ واقعی سیستم‌عامل را تغییر نمی‌دهد.

## وضعیت فعلی

کد اولیهٔ تیم از فایل `main.cpp` تحویل‌شده وارد `src/main.cpp` شده است. این نسخه فعلاً یکپارچه است و نقطهٔ شروع بازآرایی و تکمیل تیم محسوب می‌شود؛ قبل از تحویل، خروجی‌ها و پیام‌های خطا باید با PDF تطبیق داده شوند.

## ساخت و اجرا

```bash
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp -o linux-sim
./linux-sim
```

برای خروج:

```text
exit
```

## تقسیم کار

طبق پیشنهاد بخش ۱۳ PDF (صفحهٔ ۱۹):

### عضو A — فایل‌سیستم و دستورات پایه
- `Node`, `File`, `Directory`
- `FileSystem`: درخت اولیه، مسیرها، `resolve`, `resolveParent`, `pwd`
- وضعیت اولیهٔ فایل‌سیستم
- دستورات `pwd`, `cd`, `ls`, `file`
- تست‌های واحد مربوط به مسیرها و دستورات پایه

### عضو B — پوسته و دستورات تکمیلی
- `Command` و کلاس‌های دستور
- `Shell`: tokenize، حلقهٔ اجرا، prompt، EOF و دستور ناشناخته
- گسترش `~` و Wildcardها
- مدیریت Exception و جداسازی ورودی/خروجی
- دستورات `nano`, `mv`, `exit`
- تست‌های پوسته، Wildcard و دستورات تکمیلی

هر دو عضو باید در طراحی اولیهٔ رابط بین `FileSystem`، `Node`، `Command` و `Shell` مشارکت کنند؛ سپس پیاده‌سازی‌ها را طبق برنچ‌های زیر جداگانه جلو ببرند.

## ترتیب برنچ‌ها و Pull Requestها

برنچ‌ها به ترتیب زیر ساخته شده‌اند. هر برنچ از `develop` گرفته می‌شود؛ پس از تکمیل، تست و بازبینی، برای `develop` یک Pull Request باز کنید. برنچ بعدی را پس از ادغام قبلی از `develop` به‌روز بسازید.

| ترتیب | Branch | مسئول | خروجی مورد انتظار |
|---:|---|---|---|
| 1 | `feature/01-filesystem` | A | جداسازی و تکمیل مدل Node/File/Directory و FileSystem و حل مسیر |
| 2 | `feature/02-shell-core` | B | جداسازی Command/Shell، حلقهٔ prompt، tokenize، Exception و streamها |
| 3 | `feature/03-basic-commands` | A | پیاده‌سازی/تطبیق دقیق `pwd`, `cd`, `ls`, `file` |
| 4 | `feature/04-wildcards-and-advanced-commands` | B | Wildcard، `nano`, `mv`, `exit` و خطاهای دقیق |
| 5 | `feature/05-tests-and-creativity` | مشترک | حداقل ۱۰ تست خودکار و حداقل دو قابلیت خلاقانهٔ مستند و تست‌شده |
| 6 | `docs/uml-readme-final` | مشترک | README نهایی، UML، راهنمای اجرا و تگ نسخه |

## قراردادهای مهم PDF

- سیستم‌فایل فقط در حافظه است؛ استفاده از `system()`, `std::filesystem` یا فایل‌های واقعی ممنوع است.
- نام فرزندان پوشه در `std::map` نگهداری شود.
- `Node` پایهٔ چندریختی و `File` و `Directory` مشتق از آن باشند.
- هر دستور کلاس جداگانه‌ای مشتق از `Command` داشته باشد و نگاشت دستورها در `std::map` باشد؛ زنجیرهٔ `if/else if` برای انتخاب دستور ممنوع است.
- خطاها با Exception گزارش شوند.
- کلاس‌های فایل‌سیستم و دستورها مستقیماً از `cin/cout` استفاده نکنند؛ ورودی/خروجی از طریق `istream` و `ostream` تزریق شود.
- نشت حافظه نداشته باشید؛ مالکیت اشاره‌گرها را روشن و امن کنید.
- حداقل ۱۰ تست خودکار بنویسید.
- قابلیت‌های خلاقانه نباید خروجی پیش‌فرض دستورات اصلی را تغییر دهند. حداقل دو قابلیت باید در README توضیح و برای هرکدام تست نوشته شود.

## قالب پیشنهادی Commit

از پیام‌های کوتاه و معنادار استفاده کنید:

```text
feat(filesystem): implement path resolution
fix(ls): match multi-path output format
refactor(shell): inject input and output streams
test(mv): cover overwrite and directory cases
docs(readme): document team responsibilities
```

هر commit باید یک تغییر کوچک و قابل توضیح داشته باشد. Commit صوری یا صرفاً تغییر نام فایل نزنید. سهم commitهای معنادار هر عضو باید متوازن باشد؛ PDF حداقل سهم ۴۰٪ را برای هر عضو گوشزد کرده است.

## جریان پیشنهادی کار

```bash
git switch develop
git pull origin develop
git switch -c feature/01-filesystem
# تغییرات خود را انجام دهید
git add .
git commit -m "refactor(filesystem): separate virtual filesystem"
git push -u origin feature/01-filesystem
```

سپس در GitHub یک Pull Request از برنچ feature به `develop` باز کنید. بعد از merge:

```bash
git switch develop
git pull origin develop
git switch -c feature/02-shell-core
```

برای تحویل نهایی، پس از تست کامل، `develop` را با Pull Request به `main` ادغام و یک تگ مانند `phase-1.0` ایجاد کنید.
