<div align="center">

<img src="resources/shotnote.png" width="96" alt="Biểu tượng ShotNote">

# ShotNote

Chụp màn hình, quét chọn một vùng và chú thích ngay tại chỗ.<br>
Mũi tên, khoanh tròn, ghi chú, đánh số, làm mờ — xong thì dán vào bất cứ đâu.

![Phiên bản](https://img.shields.io/badge/phi%C3%AAn_b%E1%BA%A3n-1.0.2-1E88E5)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52)
![Giấy phép MIT](https://img.shields.io/badge/gi%E1%BA%A5y_ph%C3%A9p-MIT-blue)
![Windows](https://img.shields.io/badge/Windows-10-0078D6)
![macOS](https://img.shields.io/badge/macOS-15-555555)
![Linux](https://img.shields.io/badge/Linux-Ubuntu_24.04-E95420)

[Tải về](#tải-về) · [Cách dùng](#cách-dùng) · [Phím tắt](#phím-tắt) · [Hỏi đáp](#hỏi-đáp) · [Dựng từ mã nguồn](#dựng-từ-mã-nguồn) · [English](README.md)

![Ảnh chụp với mũi tên, khoanh tròn, ghi chú, đánh số, đánh dấu và vùng làm mờ](docs/images/editor.png)

</div>

## Nhanh, gọn, ngay tại chỗ

| | |
| --- | --- |
| **Một phím là chụp** | `PrintScreen` trên Windows, `⌘⇧2` trên macOS, chạy ngầm sẵn để nhận phím. |
| **Vẽ ngay trên màn hình** | Quét xong, thanh công cụ hiện **cạnh vùng chọn**: vẽ, sao chép rồi đóng, không cần mở cửa sổ nào. |
| **Sửa lại được hết** | Mọi chú thích vẫn **dời, đổi cỡ, đổi màu** được, và hoàn tác được từng bước, kể cả lúc cắt ảnh. |

## Tải về

| Hệ điều hành | Tệp | Trạng thái |
| --- | --- | --- |
| Windows 10 | [**ShotNote-Setup-1.0.2.exe**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-Setup-1.0.2.exe) (bộ cài, không cần quyền quản trị) | Đã kiểm tra |
| Windows 11 | [**ShotNote-Setup-1.0.2.exe**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-Setup-1.0.2.exe) | Chưa kiểm tra |
| macOS 15, Apple Silicon | [**ShotNote-1.0.1-macOS.zip**](https://github.com/tadangky/ShotNote/releases/download/v1.0.1/ShotNote-1.0.1-macOS.zip) (giải nén, kéo `shotnote.app` vào Applications) | Đã kiểm tra |
| Linux, X11 | [**ShotNote-1.0.2-x86_64.AppImage**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-1.0.2-x86_64.AppImage) (một tệp, đã kèm Qt) | Đã kiểm tra trên Ubuntu 24.04 (GNOME, NVIDIA, hai màn hình) |
| Linux, Wayland | [**ShotNote-1.0.2-x86_64.AppImage**](https://github.com/tadangky/ShotNote/releases/download/v1.0.2/ShotNote-1.0.2-x86_64.AppImage) | Chụp được trên Ubuntu 24.04 (GNOME, NVIDIA) sau khi GNOME cho phép, xem phần hỏi đáp bên dưới; chưa kiểm tra desktop khác |

Tất cả có trên trang [Releases](https://github.com/tadangky/ShotNote/releases). Bản macOS vẫn là 1.0.1, vì 1.0.2 chỉ
thay đổi phần Linux. Muốn tự tạo bản cài, xem [Dựng từ mã nguồn](#dựng-từ-mã-nguồn).

Gặp lỗi, bạn báo giúp tại [Issues](https://github.com/tadangky/ShotNote/issues).

## Cách dùng

### Chụp một vùng

1. Bấm `PrintScreen` (Windows), `⌘⇧2` (macOS), hoặc `Ctrl+N` khi đang mở ứng dụng.
2. **Kéo** để chọn vùng. Bấm mà không kéo thì lấy cả màn hình; `Esc` để thôi.
3. Vùng chọn nằm nguyên trên màn hình, kèm **thanh công cụ** bên cạnh. Vẽ luôn trên đó.
4. Bấm **Sao chép** (hoặc `Enter`) rồi dán vào chương trình bất kỳ bằng `Ctrl+V`.

![Kéo để chọn vùng cần chụp, kèm kích thước và thanh công cụ chú thích](docs/images/select-area.png)

Kéo các điểm tròn để đổi kích thước vùng; kéo bên trong bằng công cụ Chọn (`V`) để dời vùng. Khi chưa vẽ gì, kéo bên
ngoài để quét lại. Muốn làm tiếp trong cửa sổ ứng dụng, bấm `Ctrl+O`: hình đã vẽ vẫn sửa được.

### Chụp cả màn hình

1. Bấm `Ctrl+Shift+PrintScreen` (Windows), `⌘⇧1` (macOS), hoặc `Ctrl+Shift+N` khi đang mở ứng dụng.
2. Ảnh **được sao chép ngay**: bấm `Ctrl+V` để dán.
3. Một ảnh nhỏ hiện ở góc dưới bên phải trong 6 giây, lâu hơn nếu bạn để chuột trên ảnh. Bấm vào để mở ảnh trong ứng
   dụng. Nếu ảnh nhỏ đã biến mất, mở ứng dụng rồi bấm `Ctrl+V`.

Khi chụp từ chính cửa sổ ứng dụng, ảnh mở luôn trong đó và cũng được sao chép.

Trên Linux dùng Wayland, ảnh cả màn hình mở thẳng trong ứng dụng và không tự sao chép, vì Wayland không cho chương trình
chạy ngầm đặt vị trí cửa sổ hay dùng bộ nhớ tạm.

### Chỉnh ảnh trong cửa sổ ứng dụng

- **Cắt ảnh:** bấm `C`, kéo chọn vùng cần giữ. Kéo các điểm nắm để đổi kích thước, kéo bên trong để dời vùng, rồi
  bấm `Enter`, bấm đúp vào vùng hoặc nút **Cắt ảnh**. `Esc` để bỏ vùng chọn. Khi chưa cắt, lưu và sao chép vẫn lấy
  toàn bộ ảnh.
- **Làm lại từ đầu:** Sửa > **Khôi phục ảnh gốc** bỏ mọi chú thích và phần đã cắt trong một bước; `Ctrl+Z` đưa
  chúng trở lại.
- **Dời thanh công cụ:** kéo tay nắm chấm nhỏ ở đầu thanh sang cạnh khác hoặc để nổi riêng. Xem > **Đặt lại thanh
  công cụ** đưa tất cả về chỗ ban đầu, kể cả thanh đang bị ẩn. Vị trí không được lưu lại khi thoát hẳn ứng dụng.
- **Mở ảnh có sẵn:** Tệp > Mở, hoặc dán ảnh bằng `Ctrl+V`.

### Chạy ngầm

Đóng cửa sổ thì ứng dụng hỏi có lưu ảnh chưa lưu không, rồi **chạy ngầm** để nhận phím tắt. Ứng dụng không có biểu
tượng ở khay hệ thống, và trên macOS cũng ẩn khỏi Dock khi không có cửa sổ nào mở.

- **Mở lại cửa sổ:** mở ứng dụng thêm lần nữa.
- **Tắt hẳn:** Tệp > **Thoát** (`Ctrl+Q`), hoặc chạy `shotnote --quit`.
- **Khởi động cùng máy:** xem [bên dưới](#khởi-động-cùng-máy-tính).

### Mở lần đầu trên macOS

1. Giải nén **ShotNote-1.0.1-macOS.zip** rồi kéo **shotnote.app** vào thư mục **Applications**.
2. Ứng dụng chưa được Apple ký, nên lần đầu macOS sẽ chặn. Vào **System Settings > Privacy & Security**, bấm
   **Open Anyway**, hoặc bấm chuột phải vào ứng dụng rồi chọn **Open**.
3. Lần chụp đầu, macOS hỏi quyền **Ghi màn hình (Screen Recording)**. Bật ShotNote trong danh sách, rồi **thoát
   hẳn và mở lại** ứng dụng. Tệp > Cài đặt cho biết quyền đã bật chưa và có nút mở đúng trang cài đặt.

### Khởi động cùng máy tính

Bật **Khởi động cùng máy tính** trong menu Tệp (mặc định tắt). Sau khi đăng nhập, ứng dụng chạy ngầm
(`shotnote --tray`). Không cần quyền quản trị; thiết lập chỉ áp dụng cho tài khoản hiện tại và cho đúng bản đang mở:
nếu chuyển thư mục ứng dụng, hãy bật lại. Trước khi xóa ứng dụng, hãy tắt mục này.

| Hệ | Nơi lưu |
| --- | --- |
| Windows | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, giá trị `shotnote` |
| macOS | `~/Library/LaunchAgents/io.github.tadangky.shotnote.plist` |
| Linux | `~/.config/autostart/shotnote.desktop` |

## Tính năng

- **Chụp** một vùng hoặc cả màn hình, ngay bằng phím tắt hoặc sau thời gian hẹn.
- **Chú thích tại chỗ:** thanh công cụ nhỏ cạnh vùng chọn; vùng chọn vẫn dời và đổi cỡ được.
- **Vẽ** mũi tên, đường thẳng, chữ nhật, khoanh tròn, bút, bút đánh dấu, ghi chú và số thứ tự.
- **Làm mờ** hoặc **cắt** một phần ảnh.
- **Hoàn tác, làm lại** mọi thao tác, kể cả cắt ảnh. Chú thích luôn sửa được: dời, đổi cỡ, đổi màu, xóa.
- **Lưu** PNG hoặc JPEG, **sao chép** vào bộ nhớ tạm, **mở** hoặc **dán** ảnh có sẵn.
- **Chạy ngầm**, không chiếm khay hệ thống, có thể khởi động cùng máy.
- Giao diện **tiếng Anh và tiếng Việt**, giao diện sáng và tối, phím tắt tự đổi được.

## Phím tắt

Trên macOS, thay `Ctrl` bằng `⌘`.

| Phím | Chức năng |
| --- | --- |
| `PrintScreen` / `Ctrl+PrintScreen` (Windows), `⌘⇧2` (macOS) | Chụp một vùng, ở mọi nơi |
| `Ctrl+Shift+PrintScreen` (Windows), `⌘⇧1` (macOS) | Chụp màn hình có con trỏ, ở mọi nơi |
| `Ctrl+N` / `Ctrl+Shift+N` | Chụp một vùng / cả màn hình, từ cửa sổ ứng dụng |
| `Ctrl+,` | Cài đặt phím tắt và ngôn ngữ |
| `Ctrl+Z` / `Ctrl+Y` hoặc `Ctrl+Shift+Z` | Hoàn tác / Làm lại |
| `Ctrl+S` / `Ctrl+C` / `Ctrl+V` | Lưu / Sao chép / Dán ảnh |
| `Ctrl+Enter`, `Esc` hoặc bấm ra ngoài | Kết thúc ghi chú |
| `Ctrl` + lăn chuột, `Ctrl+0`, `Ctrl+9` | Thu phóng, kích thước thật, vừa cửa sổ |

**Khi đang chọn vùng:**

| Phím | Chức năng |
| --- | --- |
| Nút **Sao chép**, `Enter` hoặc `Ctrl+C` | Sao chép và đóng |
| `Ctrl+S` | Lưu ra tệp và đóng |
| `Ctrl+O` | Làm tiếp trong cửa sổ ứng dụng |
| Lăn chuột | Đổi độ dày hoặc cỡ chữ |
| `Esc` | Đóng, không sao chép |

**Phím công cụ** (dùng cả trong cửa sổ lẫn khi chọn vùng). Giữ `Shift` khi vẽ để có hình tròn, hình vuông hoặc góc 45°.

| Phím | Công cụ | Phím | Công cụ |
| --- | --- | --- | --- |
| `V` | Chọn và dời | `H` | Bút đánh dấu |
| `A` | Mũi tên | `T` | Ghi chú |
| `L` | Đường thẳng | `N` | Đánh số |
| `R` | Chữ nhật | `M` | Làm mờ |
| `E` | Khoanh tròn | `C` | Chọn và cắt |
| `P` | Bút | | |

### Đổi phím tắt

Tệp > **Cài đặt** (`Ctrl+,`) đổi ngôn ngữ ngay, không cần khởi động lại. Trên Windows và macOS còn đổi được các phím
dùng ở mọi nơi: bấm vào ô rồi bấm phím mới, hoặc xóa trống ô để tắt phím đó. **Phím mặc định** đưa về các phím ở bảng
trên.

- Chữ, số và các phím tương tự cần thêm `Ctrl`, `Alt` hoặc phím Windows; trên macOS là `⌘`, `⌥` hoặc `⌃`.
- Phím mà chương trình khác đang giữ sẽ bị từ chối.
- Trên macOS, tránh `⌘⇧3` đến `⌘⇧6`: công cụ chụp màn hình của macOS giữ các phím này.

### Phím Print Screen trên Windows

Mục này áp dụng khi `PrintScreen` là một trong các phím tắt trong Cài đặt. Phím chỉ hoạt động khi ứng dụng đang chạy
(kể cả khi chạy ngầm). Vùng chọn hiện ra ngay, không theo thời gian hẹn giờ; nếu ảnh cũ có chú thích chưa lưu, ứng
dụng hỏi khi bạn mở ảnh mới. Trong lúc ứng dụng chạy, `PrintScreen` không còn chép màn hình vào bộ nhớ tạm như mặc
định của Windows; `Alt+PrintScreen` không đổi.

### Phím tắt trên Linux

Ứng dụng tự đăng ký phím tắt trên Windows và macOS. Trên Linux, gán phím (ví dụ `Print`) trong cài đặt của hệ điều
hành cho lệnh `shotnote --region` hoặc `shotnote --screen`. Nếu ứng dụng đang chạy, lệnh được chuyển tới bản đang chạy.

```sh
shotnote --region   # chọn vùng
shotnote --screen   # chụp màn hình có con trỏ
```

Trên Linux dùng GNOME (mặc định của Ubuntu), có sẵn script gán phím `Print Screen` để chọn vùng. Chạy bằng tài khoản
thường, không dùng `sudo`:

```sh
scripts/app.sh shortcut on    # Print Screen chọn vùng bằng ShotNote
scripts/app.sh shortcut off   # trả phím lại cho công cụ chụp của GNOME
```

Phím mở bản trong `build`, nên hãy chạy lại `shortcut on` sau khi chuyển thư mục mã nguồn, và chạy `shortcut off`
trước khi xóa thư mục. `Shift+PrintScreen` và `Alt+PrintScreen` vẫn giữ chức năng của GNOME. Với AppImage, gán phím
trong cài đặt hệ thống cho lệnh `<đường dẫn>/ShotNote-1.0.2-x86_64.AppImage --region`.

## Hỏi đáp

<details>
<summary><b>Bấm Print Screen mà Windows lại mở công cụ cắt ảnh của nó?</b></summary>

Tắt tùy chọn dùng phím Print Screen cho công cụ đó trong Cài đặt > Trợ năng > Bàn phím (Windows 10: Cài đặt > Dễ truy
cập > Bàn phím), rồi khởi động lại ShotNote. Trong lúc ShotNote chạy, `PrintScreen` không còn chép màn hình vào bộ nhớ
tạm như mặc định của Windows; `Alt+PrintScreen` không đổi.

</details>

<details>
<summary><b>macOS: đã bật quyền Ghi màn hình mà vẫn không chụp được?</b></summary>

macOS chỉ áp dụng quyền mới khi ứng dụng khởi động lại: thoát hẳn bằng Tệp > Thoát rồi mở lại. Nếu vẫn không được, xóa
ShotNote khỏi danh sách trong System Settings > Privacy & Security > Screen Recording (nút `−`), mở lại ứng dụng và
cấp quyền lần nữa.

</details>

<details>
<summary><b>Linux, Wayland: công cụ chụp màn hình của GNOME mở ra?</b></summary>

GNOME chỉ hỏi quyền chụp màn hình khi ứng dụng đang được focus, nên lệnh chụp từ nền bị từ chối. Khi đó ShotNote mở công
cụ của GNOME: chụp ở đó, ảnh sẽ mở trong ShotNote. GNOME cũng giữ một bản trong thư mục ảnh chụp màn hình của nó. Để cho
phép ShotNote chụp thẳng khi được khởi động cùng máy, chạy lệnh này một lần:

```bash
gdbus call --session --dest org.freedesktop.impl.portal.PermissionStore \
  --object-path /org/freedesktop/impl/portal/PermissionStore \
  --method org.freedesktop.impl.portal.PermissionStore.SetPermission \
  screenshot true screenshot shotnote "['yes']"
```

Dùng `"['no']"` để thu hồi quyền. Tên `shotnote` lấy từ mục khởi động cùng máy; bản được mở theo cách khác có thể mang
tên khác hoặc không có tên. Khi không có tên, bấm "Cho phép" trong câu hỏi của GNOME là cho phép mọi chương trình không
xác định được tên.

Màn hình nháy một cái là dấu hiệu GNOME vừa chụp. ShotNote không tắt được hiệu ứng này; phiên X11 ("Ubuntu on Xorg" ở màn
hình đăng nhập) thì không có.

</details>

<details>
<summary><b>Linux: gõ tiếng Việt bằng Fcitx không được?</b></summary>

Cần Fcitx 5 có phần hỗ trợ IBus (gói `fcitx5-modules` trên Debian, Ubuntu) và bản dựng với Qt 6.7 trở lên; Fcitx 4
không được hỗ trợ. Nếu chỉ gõ được chữ không dấu, hãy mở
Fcitx trước, rồi thoát hẳn ShotNote và mở lại. Khi khởi động cùng máy, ứng dụng chờ Fcitx tối đa 10 giây.

</details>

<details>
<summary><b>Làm mờ có che kín thông tin nhạy cảm không?</b></summary>

Làm mờ lấy trung bình từng khối, nên ảnh xuất ra không còn điểm ảnh gốc, nhưng chữ lớn vẫn có thể đoán được. Với mật
khẩu hoặc dữ liệu nhạy cảm, hãy cắt bỏ vùng đó.

</details>

<details>
<summary><b>Gỡ ShotNote thế nào?</b></summary>

Trước hết tắt **Khởi động cùng máy tính** trong menu Tệp, rồi thoát ứng dụng.

- **Windows:** gỡ trong Cài đặt > Ứng dụng. Bộ gỡ cũng xóa mục khởi động cùng máy.
- **macOS:** kéo **shotnote.app** vào Thùng rác.
- **Linux:** xóa tệp AppImage.

Mục khởi động cùng máy nằm ở `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (Windows),
`~/Library/LaunchAgents/io.github.tadangky.shotnote.plist` (macOS) hoặc `~/.config/autostart/shotnote.desktop` (Linux).

</details>

## Có gì mới

**1.0.2** (30/12/2026)

- Linux, Wayland: chụp được trên GNOME. Khi GNOME từ chối lệnh chụp từ nền, công cụ chụp của GNOME mở ra và ảnh được đưa
  vào ShotNote. Phần [Hỏi đáp](#hỏi-đáp) có cách cho phép chụp thẳng.
- Windows, macOS và X11 không thay đổi.

**1.0.1** (29/12/2026)

- Chú thích ngay trên vùng vừa chọn, với thanh công cụ bên cạnh; ảnh cả màn hình được sao chép ngay và hiện ảnh nhỏ ở góc.
- Cửa sổ Cài đặt: đổi phím tắt và ngôn ngữ, áp dụng ngay.
- macOS: phím tắt ở mọi nơi (mặc định `⌘⇧2`, `⌘⇧1`), hướng dẫn cấp quyền Ghi màn hình, ẩn khỏi Dock khi chạy ngầm,
  biểu tượng riêng.
- Linux: tạo AppImage, gõ tiếng Việt bằng Fcitx 5, gán phím Print Screen trên GNOME.
- Khôi phục ảnh gốc, đặt lại thanh công cụ, dời thanh công cụ.
- Lệnh `setup` tự tải Qt và công cụ dựng.

**1.0.0** (24/12/2026)

- Bản đầu tiên: chụp vùng hoặc cả màn hình, chú thích, làm mờ, cắt ảnh, hoàn tác.
- Giao diện sáng và tối, tiếng Anh và tiếng Việt.
- Bộ cài Windows dựng bằng Inno Setup.

## Dựng từ mã nguồn

Cần Qt 6.5 trở lên (Widgets, Network, Linguist Tools; Linux thêm DBus) và CMake 3.21 trở lên.

```sh
git clone https://github.com/tadangky/ShotNote.git
cd ShotNote
```

| Việc cần làm | Windows | Linux, macOS |
| --- | --- | --- |
| Tải Qt và công cụ dựng, chỉ một lần | `scripts\app.cmd setup` | `scripts/app.sh setup` |
| Dựng | `scripts\app.cmd build` | `scripts/app.sh build` |
| Chạy (tự dựng nếu chưa có) | `scripts\app.cmd run` | `scripts/app.sh run` |
| Chạy và chụp vùng ngay | `scripts\app.cmd run --region` | `scripts/app.sh run --region` |
| Chạy test | `scripts\app.cmd test` | `scripts/app.sh test` |
| Đóng gói vào `dist` (macOS: `dist/ShotNote-<phiên bản>`) | `scripts\app.cmd package` | `scripts/app.sh package` |
| Tạo bộ cài trong `dist` | `scripts\app.cmd installer` | |
| Tạo AppImage trong `dist` | | `scripts/app.sh appimage` (Linux) |
| Xóa `build` và `dist` | `scripts\app.cmd clean` | `scripts/app.sh clean` |

- Script tự tìm bản Qt mới nhất trong `C:\Qt` hoặc `~/Qt` (macOS tìm thêm Homebrew, Linux tìm thêm Qt của hệ thống).
  Đặt `QT_DIR` để chọn bản khác, `BUILD_TYPE=Debug` để dựng bản gỡ lỗi. Bộ Qt MSVC cần chạy từ Developer PowerShell.
- `run` không dựng lại khi đã có bản dựng; sau khi sửa mã, chạy `build` trước.
- `build`, `test` và `package` tự đóng ứng dụng đang chạy từ `build` (bằng `shotnote --quit`). Nếu còn ảnh chưa lưu,
  ứng dụng sẽ hỏi trước; script không buộc đóng khi chưa hỏi bạn.
- Mỗi lúc chỉ có một bản ứng dụng chạy. Nếu bản đã cài hoặc AppImage đang chạy, `run` dừng lại và cho biết bản đó nằm
  ở đâu. Thoát bản đó bằng `run --quit`, rồi chạy lại `run`.
- Sau khi đổi `QT_DIR` hoặc `WITH_PORTAL`, chạy `clean` rồi dựng lại.
- Trên Linux, `scripts/app.sh package` hiện chưa kèm plugin Wayland của Qt, nên chỉ dùng bản đó trên X11. Bản AppImage
  đã kèm plugin này.

### Cài Qt và công cụ dựng

`build` không tự tải gì. Trên máy chưa có Qt, chạy `setup` một lần. Lệnh này dùng
[aqtinstall](https://github.com/miurahr/aqtinstall) để tải các gói Qt chính thức, không cần tài khoản Qt, và bỏ qua
những gì đã có.

| Hệ | `setup` làm gì |
| --- | --- |
| Windows | Tải Qt, MinGW, CMake và Ninja vào `C:\Qt`. Không cần quyền quản trị hay Python. |
| Linux (x86_64) | Tải Qt vào `~/Qt`. Nếu thiếu gói hệ thống, lệnh liệt kê trước để bạn cài bằng `sudo apt`. |
| macOS | Chạy `brew install qt cmake ninja`. |

- Đặt `QT_ROOT` để dùng thư mục khác `C:\Qt` hoặc `~/Qt`. Khi đó cũng phải đặt nó cho các lệnh khác.
- `setup` cài Qt 6.10.3, vì aqtinstall 3.3.0 không cài được Qt 6.11 trở lên trên Windows. Số phiên bản nằm ở đầu
  `scripts/app.ps1` và `scripts/app.sh`; hãy giữ hai file giống nhau.
- Cũng có thể dùng Qt Online Installer. Trên Windows, chọn bộ MinGW 64-bit, và MinGW, CMake, Ninja trong mục Tools.
- Bản phân phối Linux có Qt 6.5 trở lên có thể dùng gói của hệ thống. Trên Debian/Ubuntu là `build-essential cmake
  ninja-build qt6-base-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libgl1-mesa-dev`. Ubuntu 24.04 chỉ có
  Qt 6.4, quá cũ, nên hãy dùng `setup`.

### Bộ cài Windows

`scripts\app.cmd installer` cần [Inno Setup 6](https://jrsoftware.org/isdl.php) và tạo
`dist\ShotNote-Setup-<phiên bản>.exe`. Phiên bản lấy từ `project()` trong `CMakeLists.txt`, nên hãy tăng ở đó trước
khi phát hành.

- Cài cho tài khoản hiện tại, không cần quyền quản trị, vào `%LocalAppData%\Programs\ShotNote`. Chạy bộ cài mới
  hơn sẽ nâng cấp bản đã cài.
- Khi cài và gỡ, bộ cài yêu cầu ứng dụng đang chạy tự thoát trước để không mất ảnh chưa lưu.
- Khi gỡ, mục "Khởi động cùng máy tính" của bản đã cài cũng được xóa.
- Bộ cài chưa được ký số nên Windows SmartScreen có thể cảnh báo nhà phát hành không xác định.
- Không đổi `AppId` trong `installer/shotnote.iss`: Windows dùng nó để nhận ra bản đã cài.

### Gói macOS

`scripts/app.sh package` tạo `dist/ShotNote-<phiên bản>/shotnote.app`, đã kèm Qt.

- Ứng dụng được ký tạm (ad-hoc) theo bundle id `io.github.tadangky.shotnote`, sau mỗi lần `build` và `package`. Nhờ
  vậy dựng lại không làm mất quyền Ghi màn hình. Đây không phải chữ ký của Apple, nên lần mở đầu macOS vẫn hỏi.
- Biểu tượng `resources/shotnote.icns` vẽ từ `appIconImage()` trong `src/ui/icons.cpp`; nếu đổi hình, tạo lại tệp này.

### Linux AppImage

`scripts/app.sh appimage` tạo `dist/ShotNote-<phiên bản>-x86_64.AppImage`, một file khoảng 33 MB đã kèm Qt. Người
dùng chỉ cần cấp quyền chạy:

```sh
chmod +x ShotNote-1.0.2-x86_64.AppImage
./ShotNote-1.0.2-x86_64.AppImage
```

- Lệnh tải [linuxdeploy](https://github.com/linuxdeploy/linuxdeploy), plugin Qt của nó và AppImage runtime vào
  `build/appimage`, với phiên bản cố định và có kiểm tra SHA-256. Cần có `curl`.
- File chạy được trên máy có glibc bằng hoặc mới hơn máy đã tạo ra nó. Tạo trên Ubuntu 24.04 thì cần glibc 2.38 trở
  lên. Muốn hỗ trợ hệ cũ hơn, hãy tạo trên hệ cũ nhất cần hỗ trợ.
- Nếu máy không có FUSE, chạy kèm `--appimage-extract-and-run`.
- Đặt file ở một chỗ cố định, ví dụ `~/Applications`, trước khi bật "Khởi động cùng máy tính" hoặc gán phím tắt.
- `scripts/app.sh shortcut` chỉ dành cho bản trong `build`. Với AppImage, gán phím trong cài đặt hệ thống như ở
  [Phím tắt trên Linux](#phím-tắt-trên-linux).
- Nếu lệnh thất bại, xem log đầy đủ trong `build/appimage/log.txt`.

### Kiểm thử và bản dịch

CTest chạy không cần màn hình. Để thử chụp màn hình thật, chạy `test_shotnote capturesRealScreen` trên máy có desktop.
Đặt `SHOT_DIR=<thư mục>` khi chạy test để lưu ảnh giao diện sáng, tối và hẹp.

Sau khi đổi chuỗi hiển thị: `cmake --build build --target update_translations`, rồi dịch trong
`translations/shotnote_vi.ts`.

### Kiến trúc

| Thư mục trong `src` | Nội dung |
| --- | --- |
| `capture` | Chụp màn hình, chọn vùng kèm thanh công cụ, ảnh nhỏ ở góc |
| `editor` | Ảnh, chú thích và vùng vẽ |
| `ui` | Màu, kích thước và biểu tượng dùng chung |
| `app` | Cửa sổ chính, cài đặt, phím tắt, ngôn ngữ, khởi động cùng máy, quyền và Dock trên macOS |

`capture` và `app` dùng `editor` và `ui`; chỉ `app` dùng `capture`. Khi include, ghi cả thư mục, ví dụ
`#include "editor/canvas.h"`.

- `Document`: ảnh gốc, danh sách chú thích và lịch sử `QUndoStack`. Ảnh gốc không bao giờ bị sửa; mỗi bước hoàn tác
  lưu trạng thái trước và sau. Tọa độ là điểm ảnh của ảnh gốc.
- `Canvas`: hiển thị và biến thao tác chuột, phím thành các bước hoàn tác được.
- `ScreenCapturer`: `QScreen::grabWindow` trên Windows, macOS và X11; `PortalCapture` (xdg-desktop-portal) trên
  Wayland, bật bằng `WITH_PORTAL`, mặc định chỉ bật trên Linux. Khi bị từ chối, nó chuyển sang công cụ chụp của desktop.
- `RegionSelector`: một lớp phủ trên mỗi màn hình, nên một vùng chọn không trải qua hai màn hình. Khi vẽ ngay trên đó,
  nó dùng chung `Document` và `Canvas` với cửa sổ chính; `RegionBar` là thanh công cụ bên cạnh.
- `CapturePreview`: ảnh nhỏ ở góc sau khi chụp cả màn hình.
- `Hotkeys`: phím tắt ở mọi nơi, bằng `RegisterHotKey` trên Windows và `RegisterEventHotKey` trên macOS.
- `inputmethod`: bản Qt chính thức, và cả AppImage, có plugin cho IBus nhưng không có cho Fcitx. Khi `QT_IM_MODULE`
  yêu cầu Fcitx, ứng dụng thử plugin đó trước rồi nối tới Fcitx 5 qua phần hỗ trợ IBus của nó. Cần Fcitx 5 và Qt 6.7
  trở lên.
- `Theme`: giao diện phẳng, sáng và tối, trên Windows và Linux. Đổi màu trong `ui/theme.cpp`, không đặt màu ở từng widget.

## Giấy phép

Mã nguồn dùng [giấy phép MIT](LICENSE): dùng, sửa và phân phối lại tự do. Bản đóng gói có kèm các thư viện Qt, vốn có
giấy phép riêng (LGPLv3 với các module dùng ở đây).

## English

ShotNote is a screenshot and annotation tool for Windows, macOS and Linux, written in C++17 with Qt 6 Widgets. Press a
key, drag over an area and mark it up in place with arrows, circles, notes, numbers and pixelation. The full English
documentation is in [README.md](README.md).
