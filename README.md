# STKey

Bộ gõ tiếng Việt siêu nhẹ cho Windows, kèm dịch nhanh, bảng dịch và chụp màn hình để dịch.
Một file `.exe` khoảng 100 KB, không cần cài đặt. Tên **ST** đến từ Sóc Trăng.

## Phím tắt
| Phím | Chức năng |
|---|---|
| `Alt+Z` | Bật/tắt gõ tiếng Việt |
| `Alt+X` | Chọn ngôn ngữ rồi dịch đoạn đang chọn |
| `Alt+1` … `Alt+9` | Dịch nhanh theo số thứ tự: 1 Anh, 2 Việt, 3 Trung, 4 Nhật, 5 Hàn, 6 Pháp, 7 Đức, 8 Nga, 9 Tây Ban Nha |
| `Alt+S` | Khoanh vùng màn hình, đọc chữ và dịch ra tiếng Việt |
| `Alt+G` | Mở/đóng bảng dịch |
| `Alt+C` | Vẽ tranh pixel, sao chép để dán vào chat game |
| `Alt+H` | Lịch sử dịch: chọn một mục để chép lại |
| `Alt+E` | Emoji, kaomoji, ký tự đặc biệt: bấm để chép |

## Tính năng
### Gõ tiếng Việt
- Telex hoặc VNI, xuất Unicode.
- Gõ dấu sau cũng được, đặt dấu kiểu mới (hoà, quý).
- Gõ lặp để hoàn tác: `ass` → `as`, `ww` → `w`.
- Biểu tượng khay và thông báo 1 giây cho biết chế độ đang dùng.

### Dịch văn bản (`Alt+X`, `Alt+1…9`)
- Dịch đoạn đang bôi đen. Nếu chưa bôi đen, tự chọn từ con trỏ về đầu dòng.
- Dịch xong có tiếng “dịch xong”, bấm `Ctrl+V` để dán.
- Mỗi lần dịch dưới 2000 ký tự.
- Đổi tiếng báo: đặt file `dichxong.wav` cạnh `STKey.exe`.

### Bảng dịch (`Alt+G`)
- Nhập văn bản, chọn ngôn ngữ đích, bản dịch tự hiện sau khi ngừng gõ.
- Nút Sao chép và Xoá.

### Lịch sử dịch (`Alt+H`)
- Hiện 30 bản dịch gần nhất, mới nhất ở trên, lấy từ log của app.
- Bấm đúp (hoặc nút Chép bản dịch) để chép lại bản dịch, hoặc chọn Chép bản gốc.
- Nút Xoá lịch sử xoá luôn log. Lịch sử tự xoá khi bạn khởi động lại máy.
- Gồm các bản dịch từ `Alt+X`, `Alt+1…9`, `Alt+S` và nút Sao chép trong bảng dịch `Alt+G`.

### Emoji và ký tự (`Alt+E`)
- Các nhóm: mặt cười, cử chỉ và trái tim, game, kaomoji, ký tự đặc biệt.
- Bấm một mục để chép, cửa sổ tự đóng và trả lại cửa sổ đang dùng, rồi bạn bấm `Ctrl+V`.
- Game có thể không hiển thị hoặc lọc một số emoji.

### Vẽ pixel cho chat (`Alt+C`)
- Khung vẽ 64×64 điểm: chuột trái vẽ, chuột phải xoá. Có nút Xoá hết, Đảo màu.
- Bấm **Sao chép** để đổi tranh thành ký tự braille (mỗi ký tự là ô 2×4 điểm) rồi bấm `Ctrl+V` trong chat.
- Tranh tối đa 32 ký tự mỗi dòng, 16 dòng. Tiêu đề cửa sổ hiện số ký tự.
- Game có thể giới hạn độ dài tin nhắn hoặc hiển thị font khác nhau, hãy thử dán ở chế độ tuỳ chỉnh trước.

### Chụp màn hình và dịch (`Alt+S`)
- Bản dịch tiếng Việt hiện trong thông báo 2 giây và được chép sẵn vào clipboard.
- Dùng OCR của Windows, cần cài gói ngôn ngữ tương ứng với chữ trong ảnh.
- Chỉ đọc chữ, không nhận diện đồ vật hay hình ảnh.
- Nếu lỗi, thông báo và log sẽ ghi rõ nguyên nhân.

### Tiện ích
- Menu khay: chọn Telex/VNI, Bảng dịch, Xem log, Hướng dẫn sử dụng, Khởi động cùng Windows.
- Log (`%TEMP%\STKey.log`) ghi các bản dịch và lỗi, tự xoá khi mở STKey sau khi khởi động lại hoặc đăng xuất.

## Yêu cầu
- Windows 10/11 64-bit.
- Cần mạng để dịch. Gõ tiếng Việt không cần mạng.

## Quyền riêng tư
- Ứng dụng đọc phím bấm để bỏ dấu, không ghi lại phím.
- Văn bản cần dịch được gửi tới Google qua địa chỉ không chính thức, có thể ngừng hoạt động bất cứ lúc nào.
- Log chứa nội dung đã dịch. Tính năng `Alt+S` tạm ghi một file script vào thư mục Temp rồi xoá ngay.

## Lưu ý và hạn chế
- Chưa ký số nên Windows hoặc phần mềm diệt virus có thể cảnh báo.
- Phần mềm chống gian lận trong game có thể chặn ứng dụng hoặc khoá tài khoản.
- Đừng dùng `Alt+X` trong cửa sổ dòng lệnh.
- Chưa có gõ tắt, chuyển mã và tự khôi phục từ tiếng Anh.

## Tác giả và giấy phép
Tác giả: **k0rrupt**. Phát hành theo giấy phép MIT.
Giọng đọc mặc định được tạo bằng eSpeak NG.
