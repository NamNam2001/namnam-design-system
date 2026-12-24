/*
 * Widget factories: DOM structure + behavior only. All visuals live in components/*.css.
 * Widgets are "dumb" (playbook §3.2): they render props and report user intent.
 * Device logic (desired vs reported, pending, timeout) lives in NN.command(), standing in for a Module.
 * Requires specimen.js (window.DS).
 */
(function () {
  'use strict';

  const el = (...args) => DS.el(...args);
  const icon = (name, cls) => el('span', { class: `${cls} material-symbols-rounded`, 'aria-hidden': 'true', text: name });
  const FORCED = ['hover', 'pressed', 'focused'];

  // ------------------------------------------------------------- Localization
  // System strings owned by widgets/modules. Product copy (device names...) comes from the caller.
  // Locale = <html lang>; English is the default and the fallback for missing keys.
  const MESSAGES = {
    en: {
      'media.live': 'LIVE',
      'media.last': 'Last watched',
      'media.suggested': 'Suggested',
      'media.recent_videos': 'Recent',
      'media.no_recent': 'Nothing watched yet',
      'media.no_recent_hint': 'Videos you watch appear here',
      'media.previous_video': 'Previous',
      'media.next_video': 'Next',
      'media.up_next': 'Up next',
      'media.autoplay': 'Autoplay',
      'media.no_next': 'Nothing comes next',
      'media.rewind': 'Back 10 seconds',
      'media.forward': 'Forward 10 seconds',
      'media.resumed': 'Continues from {time}',
      'media.plays_in': 'Plays in {n} s',
      'media.cancel': 'Cancel',
      'media.still_watching': 'Still watching?',
      'media.stops_in': 'Stops in {n} s',
      'media.continue': 'Continue',
      'media.restart': 'Play from the start',
      'media.topics': 'Topics',
      'media.watched': '{n}% watched',
      'media.channels': 'Channels',
      'media.choose': 'Channels',
      'media.step_back': 'Previous',
      'media.step': 'Next',
      'media.recent': 'Last',
      'media.volume': 'Volume',
      'media.more': 'More',
      'media.all': 'All',
      'media.favorites': 'Favourites',
      'media.favorite': 'Favourite',
      'media.no_favorites': 'No favourites yet',
      'media.no_favorites_hint': 'While watching, tap the star to add the channel.',
      'media.sleep': 'Sleep timer',
      'media.sleep_unit': 'min',
      'media.sleep_left': '{n} min left',
      'media.schedule': 'Schedule',
      'media.schedule_of': '{name} schedule',
      'media.no_schedule': 'No schedule for this channel',
      'media.minutes_left': '{n} min left',
      'media.close': 'Close',
      'media.back': 'Back',
      'media.group.kids': 'Kids',
      'media.group.movies': 'Movies',
      'media.group.local': 'Local',
      'media.group.general': 'General',
      'media.tv': 'TV',
      'media.search': 'Find videos',
      'media.error': 'Could not load',
      'media.offline': 'Offline',
      'media.retry': 'Retry',
      'media.end': 'Video ended',
      'media.empty': 'Nothing to show',
      'media.play': 'Play',
      'media.pause': 'Pause',
      'media.seek': 'Seek',
      'media.next': 'Next channel',
      'media.previous': 'Previous channel',
      'desk.games': 'Caro',
      'desk.game': 'Game',
      'desk.gameOpening': 'Opening…',
      'desk.gameExit': 'EXIT',
      'desk.gameHold': 'HOLD TO EXIT',
      'desk.gameMemory': 'Not enough memory for the game. Try again later.',
      'desk.gameBusy': 'The device is busy. Try again later.',
      'desk.gameFile': 'The game file is missing or damaged.',
      'desk.gameStopped': 'The game stopped unexpectedly.',
      'caro.title': 'Caro',
      'caro.loading': 'Opening the game',
      'caro.yours': 'Your turn',
      'caro.thinking': 'Machine is thinking',
      'caro.won': 'You won',
      'caro.lost': 'The machine won',
      'caro.draw': 'Draw',
      'caro.failed': 'Machine cannot play',
      'caro.choose': 'Tap a cell to choose it',
      'caro.confirm': 'Tap it again or press Play',
      'caro.again': 'New game to play again',
      'caro.retry': 'New game to try again',
      'caro.play': 'Play',
      'caro.undo': 'Undo',
      'caro.new': 'New game',
      'caro.level': 'Level',
      'caro.easy': 'Easy',
      'caro.medium': 'Medium',
      'caro.hard': 'Hard',
      'caro.wins': 'You won {n}',
      'caro.losses': 'Machine won {n}',
      'caro.leave': 'Leave this game?',
      'caro.leaveBody': 'The board is cleared. The score stays.',
      'caro.keep': 'Keep playing',
      'caro.board': 'Board',
      'caro.cell': 'Row {row}, column {column}',
      'desk.apps': 'Apps',
      'desk.controls': 'Quick controls',
      'desk.calendar': 'Calendar',
      'desk.clock': 'Clock',
      'desk.today': 'Today',
      'desk.month': 'Month',
      'desk.lunar': 'Lunar',
      'desk.forecast': '4-day forecast',
      'desk.brightness': 'Brightness',
      'desk.mute': 'Mute',
      'desk.on': 'On',
      'desk.off': 'Off',
      'desk.wifi': 'Wi-Fi',
      'desk.screen': 'Screen off',
      'desk.display': 'Display',
      'desk.theme': 'Theme',
      'desk.dark': 'Dark',
      'desk.light': 'Light',
      'desk.auto': 'Auto',
      'desk.dark_now': 'Dark now',
      'desk.light_now': 'Light now',
      'desk.unavailable': 'Unavailable',
      'desk.empty': 'No apps installed',
      'desk.previous': 'Previous page',
      'desk.next': 'Next page',
      'desk.loading': 'Loading…',
      'bot.home': 'Home',
      'bot.chat': 'Chat',
      'bot.settings': 'Settings',
      'bot.connected': 'Wi-Fi connected',
      'bot.reconnecting': 'Reconnecting…',
      'bot.offline': 'Wi-Fi offline',
      'bot.activation': 'Activating…',
      'bot.upgrade': 'Updating…',
      'bot.idle': 'Say Hi ESP',
      'bot.unreachable': 'Assistant offline',
      'bot.fatal': 'Assistant unavailable',
      'bot.lunar': 'Vietnamese lunar date',
      'bot.lunar_format': 'Month {month}, day {day}, {year}',
      'bot.leap': 'Leap month',
      'bot.noLunar': 'Lunar date unavailable',
      'bot.low': 'Low',
      'bot.high': 'High',
      'bot.clear': 'Clear',
      'bot.partly': 'Partly cloudy',
      'bot.cloudy': 'Cloudy',
      'bot.rain': 'Rain',
      'bot.storm': 'Thunderstorm',
      'bot.fog': 'Fog',
      'bot.snow': 'Snow',
      'bot.unknown': 'Unknown conditions',
      'bot.heavy_rain': 'Heavy rain',
      'bot.loadingWeather': 'Loading weather…',
      'bot.noWeather': 'Weather unavailable',
      'bot.stale': 'Weather out of date',
      'bot.updated': 'Updated',
      'bot.syncing': 'Syncing time…',
      'bot.noTime': 'Time unavailable',
      'bot.you': 'You',
      'bot.assistant': 'Assistant',
      'bot.empty': 'No messages yet',
      'bot.connecting': 'Connecting…',
      'bot.listening': 'Listening…',
      'bot.thinking': 'Thinking…',
      'bot.speaking': 'Speaking…',
      'bot.interrupt': 'Interrupt',
      'bot.stopping': 'Stopping…',
      'bot.stopError': 'Could not stop',
      'bot.incomplete': 'Incomplete',
      'bot.retryVoice': 'Try saying Hi ESP again',
      'bot.setup': 'Set up Wi-Fi',
      'bot.saved': 'Saved network',
      'bot.noNetwork': 'No network configured',
      'bot.volume': 'Volume',
      'bot.language': 'Language',
      'bot.english': 'English',
      'bot.vietnamese': 'Ti\u1ebfng Vi\u1ec7t',
      'bot.about': 'About',
      'bot.version': 'Firmware version',
      'bot.noVersion': 'Version unavailable',
      'bot.loading': 'Loading settings…',
      'bot.saving': 'Saving…',
      'bot.saveError': 'Could not save. Try again.',
      'bot.confirm': 'Set up Wi-Fi?',
      'bot.warning': 'The current connection may be interrupted.',
      'bot.cancel': 'Cancel',
      'bot.scanning': 'Scanning for Wi-Fi...',
      'bot.networks': 'Wi-Fi networks',
      'bot.none': 'No networks found',
      'bot.refresh': 'Refresh',
      'bot.advanced': 'Advanced',
      'bot.other': 'Other network',
      'bot.name': 'Network name',
      'bot.secret': 'Password',
      'bot.server': 'Server URL',
      'bot.show': 'Show',
      'bot.hide': 'Hide',
      'bot.connect': 'Connect',
      'bot.next': 'Next',
      'bot.apply': 'Save',
      'bot.open': 'Open',
      'bot.secured': 'Secured',
      'bot.optional': 'Password (optional)',
      'bot.space': 'Space',
      'bot.joining': 'Connecting to Wi-Fi…',
      'bot.writing': 'Saving network…',
      'bot.success': 'Connected to',
      'bot.continue': 'Continue',
      'bot.password': 'Incorrect Wi-Fi password',
      'bot.timeout': 'Setup timed out',
      'bot.saveFault': 'Could not save the network',
      'bot.failure': 'Setup failed',
      'bot.retry': 'Retry',
      'bot.back': 'Back',
      'bot.teardown': 'Canceling setup…',
      'bot.sun': 'Sunday',
      'bot.mon': 'Monday',
      'bot.tue': 'Tuesday',
      'bot.wed': 'Wednesday',
      'bot.thu': 'Thursday',
      'bot.fri': 'Friday',
      'bot.sat': 'Saturday',
      'bot.month': 'Month',
      decrease: 'Decrease {label}',
      increase: 'Increase {label}',
      current: 'Now {value}',
      normalRange: 'normal {min}–{max}',
      sending: 'Sending to device…',
      loading: 'Loading',
      selectPlaceholder: 'Select…',
      valueNoResponse: 'Device not responding · kept previous value',
      valueRejected: 'Command rejected · kept previous value',
      offlineAdjust: 'Offline · cannot adjust',
      turningOn: 'Turning on…',
      turningOff: 'Turning off…',
      running: 'Running',
      off: 'Off',
      stateNoResponse: 'Device not responding · kept previous state',
      stateRejected: 'Command rejected · kept previous state',
      'status.ok': 'Normal',
      'status.warning': 'Warning',
      'status.critical': 'Fault',
      'status.info': 'Info',
      'status.offline': 'Offline',
      'status.stale': 'Stale',
      trendSummary: 'Trend: low {low}, high {high}, now {now}',
      trendNoData: 'Trend: no data',
      navigation: 'Main',
      'nav.home': 'Home',
      'nav.alarms': 'Alarms',
      'nav.devices': 'Devices',
      'nav.settings': 'Settings',
      navWithCount: '{label}, {count}',
      cancel: 'Cancel',
      close: 'Close',
      acknowledge: 'Acknowledge',
      // AlarmCenter module (RFC 003)
      'level.critical': 'Critical',
      'level.warning': 'Warning',
      'level.info': 'Info',
      'event.raised': 'Raised',
      'event.acknowledged': 'Acknowledged',
      'event.cleared': 'Back to normal',
      view: 'View',
      alarmCount: '{n} alarms',
      ofTotal: '{i} of {n}',
      backToNormalAt: 'Back to normal at {time}',
      acknowledgedAt: 'Acknowledged {time}',
      eventHistory: 'Event history',
      noEvents: 'No events yet',
      // ConnectionState and AppShell (RFC 005)
      'connection.online': 'Connected',
      'connection.reconnecting': 'Reconnecting…',
      'connection.offline': 'Offline',
      'connection.offlineSince': 'Offline since {time}',
      'connection.alarmTitle': 'Panel offline: controls are locked',
      'connection.alarmBody': 'The panel cannot reach the controller and keeps trying. Values and alarms on screen are from {time}.',
      'connection.source': 'Network',
      alarmIndicator: '{n} alarms, {level}',
      // Screens (design/screens): Home, Alarms, Area, Devices, Settings
      back: 'Back',
      tryAgain: 'Try again',
      'area.critical.one': '{n} critical alarm',
      'area.critical.other': '{n} critical alarms',
      'area.warning.one': '{n} warning',
      'area.warning.other': '{n} warnings',
      'home.empty.title': 'No areas yet',
      'home.empty.body': 'Add them in the controller setup.',
      'home.error.title': 'Could not read the configuration',
      'home.error.body': 'Last try {time}. The panel keeps trying.',
      'alarms.active': 'Active',
      'alarms.none': 'No active alarms',
      'idle.wake': 'Wake display',
      'idle.activeAlarms.one': '{n} alarm active',
      'idle.activeAlarms.other': '{n} alarms active',
      'idle.alarmSummary': '{count} · {level}',
      waitingAck: 'Back to normal, waiting for acknowledgment',
      'settings.display': 'Display',
      'settings.theme': 'Theme',
      'settings.theme.dark': 'Dark',
      'settings.theme.light': 'Light',
      'settings.language': 'Language',
      'settings.brightness': 'Brightness',
      'settings.network': 'Network',
      'settings.wifi': 'Wi-Fi',
      'settings.controller': 'Controller',
      'settings.system': 'System',
      'settings.update': 'Software update',
      'settings.updateAvailable': 'Version {v} is available',
      'settings.install': 'Install',
      'settings.downloading': 'Downloading update',
      'settings.upToDate': 'Up to date',
      'settings.version': 'Version',
      'settings.updateFailed': 'Download failed',
      // Language names are written in their own language (escaped here: this is the English catalog).
      'lang.en': 'English',
      'lang.vi': 'Ti\u1ebfng Vi\u1ec7t',
      // Input (RFC 013)
      showPassword: 'Show password',
      hidePassword: 'Hide password',
      clearText: 'Clear',
      // Keyboard (RFC 014)
      keyboard: 'Keyboard',
      'key.shift': 'Shift',
      'key.capsLock': 'Caps lock',
      'key.delete': 'Delete',
      'key.space': 'Space',
      'key.symbols': 'Numbers and symbols',
      'key.more': 'More symbols',
      'key.letters': 'Letters',
      'key.done': 'Done',
      'key.decimal': 'Decimal separator',
      'calendar.prev': 'Previous month',
      'calendar.next': 'Next month',
      'calendar.marked': 'has a schedule',
      'qr.label': 'QR code',
      'qr.loading': 'Making the code',
      'qr.expired': 'This code has expired',
      'qr.refresh': 'New code',
    },
    vi: {
      'media.live': 'Trực tiếp',
      'media.last': 'Đã xem',
      'media.suggested': 'Gợi ý',
      'media.recent_videos': 'Xem gần đây',
      'media.no_recent': 'Chưa xem video nào',
      'media.no_recent_hint': 'Video đã xem sẽ hiện ở đây',
      'media.previous_video': 'Bài trước',
      'media.next_video': 'Bài sau',
      'media.up_next': 'Tiếp theo',
      'media.autoplay': 'Tự phát',
      'media.no_next': 'Chưa có bài tiếp theo',
      'media.rewind': 'Lùi 10 giây',
      'media.forward': 'Tới 10 giây',
      'media.resumed': 'Xem tiếp từ {time}',
      'media.plays_in': 'Phát sau {n} giây',
      'media.cancel': 'Hủy',
      'media.still_watching': 'Bạn còn xem không?',
      'media.stops_in': 'Tự dừng sau {n} giây',
      'media.continue': 'Xem tiếp',
      'media.restart': 'Phát lại từ đầu',
      'media.topics': 'Chủ đề',
      'media.watched': 'Đã xem {n}%',
      'media.channels': 'Kênh',
      'media.choose': 'Chọn kênh',
      'media.step_back': 'Lùi kênh',
      'media.step': 'Kênh kế',
      'media.recent': 'Vừa xem',
      'media.volume': 'Âm lượng',
      'media.more': 'Thêm',
      'media.all': 'Tất cả',
      'media.favorites': 'Yêu thích',
      'media.favorite': 'Yêu thích',
      'media.no_favorites': 'Chưa có kênh yêu thích',
      'media.no_favorites_hint': 'Khi đang xem, bấm ngôi sao để thêm.',
      'media.sleep': 'Hẹn giờ tắt',
      'media.sleep_unit': 'phút',
      'media.sleep_left': 'còn {n} phút',
      'media.schedule': 'Lịch phát sóng',
      'media.schedule_of': 'Lịch {name}',
      'media.no_schedule': 'Kênh này chưa có lịch',
      'media.minutes_left': 'còn {n} phút',
      'media.close': 'Đóng',
      'media.back': 'Quay lại',
      'media.group.kids': 'Thiếu nhi',
      'media.group.movies': 'Phim',
      'media.group.local': 'Địa phương',
      'media.group.general': 'Tổng hợp',
      'media.tv': 'Truyền hình',
      'media.search': 'Tìm video',
      'media.error': 'Không tải được',
      'media.offline': 'Ngoại tuyến',
      'media.retry': 'Thử lại',
      'media.end': 'Hết video',
      'media.empty': 'Không có kết quả',
      'media.play': 'Phát',
      'media.pause': 'Tạm dừng',
      'media.seek': 'Tua video',
      'media.next': 'Kênh tiếp theo',
      'media.previous': 'Kênh trước',
      'desk.games': 'Cờ caro',
      'desk.game': 'Game',
      'desk.gameOpening': 'Đang mở…',
      'desk.gameExit': 'THOÁT',
      'desk.gameHold': 'GIỮ ĐỂ THOÁT',
      'desk.gameMemory': 'Không đủ bộ nhớ để mở game. Thử lại sau.',
      'desk.gameBusy': 'Máy đang bận. Thử lại sau.',
      'desk.gameFile': 'Tệp game bị thiếu hoặc bị hỏng.',
      'desk.gameStopped': 'Game đã dừng đột ngột.',
      'caro.title': 'Cờ caro',
      'caro.loading': 'Đang mở ván cờ',
      'caro.yours': 'Đến lượt bạn',
      'caro.thinking': 'Máy đang nghĩ',
      'caro.won': 'Bạn thắng',
      'caro.lost': 'Máy thắng',
      'caro.draw': 'Hòa',
      'caro.failed': 'Máy không chơi được',
      'caro.choose': 'Chạm một ô để chọn',
      'caro.confirm': 'Chạm lần nữa hoặc bấm Đánh',
      'caro.again': 'Bấm Ván mới để chơi tiếp',
      'caro.retry': 'Bấm Ván mới để thử lại',
      'caro.play': 'Đánh',
      'caro.undo': 'Đi lại',
      'caro.new': 'Ván mới',
      'caro.level': 'Mức độ',
      'caro.easy': 'Dễ',
      'caro.medium': 'Vừa',
      'caro.hard': 'Khó',
      'caro.wins': 'Bạn thắng {n}',
      'caro.losses': 'Máy thắng {n}',
      'caro.leave': 'Bỏ ván đang chơi?',
      'caro.leaveBody': 'Bàn cờ sẽ được xóa. Tỉ số giữ nguyên.',
      'caro.keep': 'Chơi tiếp',
      'caro.board': 'Bàn cờ',
      'caro.cell': 'Hàng {row}, cột {column}',
      'desk.apps': 'Ứng dụng',
      'desk.controls': 'Điều khiển nhanh',
      'desk.calendar': 'Lịch',
      'desk.clock': 'Đồng hồ',
      'desk.today': 'Hôm nay',
      'desk.month': 'Tháng',
      'desk.lunar': 'Âm lịch',
      'desk.forecast': 'Dự báo 4 ngày',
      'desk.brightness': 'Độ sáng',
      'desk.mute': 'Tắt tiếng',
      'desk.on': 'Bật',
      'desk.off': 'Tắt',
      'desk.wifi': 'Wi-Fi',
      'desk.screen': 'Tắt màn hình',
      'desk.display': 'Màn hình',
      'desk.theme': 'Giao diện',
      'desk.dark': 'Tối',
      'desk.light': 'Sáng',
      'desk.auto': 'Tự động',
      'desk.dark_now': 'Đang tối',
      'desk.light_now': 'Đang sáng',
      'desk.unavailable': 'Chưa hỗ trợ',
      'desk.empty': 'Chưa có ứng dụng',
      'desk.previous': 'Trang trước',
      'desk.next': 'Trang sau',
      'desk.loading': 'Đang tải…',
      'bot.home': 'Trang chủ',
      'bot.chat': 'Trò chuyện',
      'bot.settings': 'Cài đặt',
      'bot.connected': 'Đã kết nối Wi-Fi',
      'bot.reconnecting': 'Đang kết nối lại…',
      'bot.offline': 'Wi-Fi ngoại tuyến',
      'bot.activation': 'Đang kích hoạt…',
      'bot.upgrade': 'Đang cập nhật…',
      'bot.idle': 'Nói Hi ESP',
      'bot.unreachable': 'Trợ lý ngoại tuyến',
      'bot.fatal': 'Trợ lý không khả dụng',
      'bot.lunar': 'Âm lịch',
      'bot.lunar_format': 'Ngày {day} tháng {month}, năm {year}',
      'bot.leap': 'Tháng nhuận',
      'bot.noLunar': 'Chưa có ngày âm lịch',
      'bot.low': 'Thấp nhất',
      'bot.high': 'Cao nhất',
      'bot.clear': 'Trời quang',
      'bot.partly': 'Có mây rải rác',
      'bot.cloudy': 'Nhiều mây',
      'bot.rain': 'Mưa',
      'bot.storm': 'Mưa dông',
      'bot.fog': 'Sương mù',
      'bot.snow': 'Tuyết',
      'bot.unknown': 'Chưa rõ thời tiết',
      'bot.heavy_rain': 'Mưa lớn',
      'bot.loadingWeather': 'Đang tải thời tiết…',
      'bot.noWeather': 'Chưa có dữ liệu thời tiết',
      'bot.stale': 'Dữ liệu thời tiết đã cũ',
      'bot.updated': 'Cập nhật lúc',
      'bot.syncing': 'Đang đồng bộ giờ…',
      'bot.noTime': 'Chưa có giờ chính xác',
      'bot.you': 'Bạn',
      'bot.assistant': 'Assistant',
      'bot.empty': 'Chưa có tin nhắn',
      'bot.connecting': 'Đang kết nối…',
      'bot.listening': 'Đang nghe…',
      'bot.thinking': 'Đang suy nghĩ…',
      'bot.speaking': 'Đang nói…',
      'bot.interrupt': 'Ngắt',
      'bot.stopping': 'Đang dừng…',
      'bot.stopError': 'Không thể dừng',
      'bot.incomplete': 'Chưa hoàn tất',
      'bot.retryVoice': 'Hãy thử nói Hi ESP lần nữa',
      'bot.setup': 'Thiết lập Wi-Fi',
      'bot.saved': 'Mạng đã lưu',
      'bot.noNetwork': 'Chưa thiết lập mạng',
      'bot.volume': 'Âm lượng',
      'bot.language': 'Ngôn ngữ',
      'bot.english': 'English',
      'bot.vietnamese': 'Tiếng Việt',
      'bot.about': 'Giới thiệu',
      'bot.version': 'Phiên bản phần mềm',
      'bot.noVersion': 'Chưa có phiên bản',
      'bot.loading': 'Đang tải cài đặt…',
      'bot.saving': 'Đang lưu…',
      'bot.saveError': 'Không thể lưu. Hãy thử lại.',
      'bot.confirm': 'Thiết lập Wi-Fi?',
      'bot.warning': 'Kết nối hiện tại có thể bị gián đoạn.',
      'bot.cancel': 'Hủy',
      'bot.scanning': 'Đang quét Wi-Fi...',
      'bot.networks': 'Mạng Wi-Fi',
      'bot.none': 'Không tìm thấy mạng',
      'bot.refresh': 'Làm mới',
      'bot.advanced': 'Nâng cao',
      'bot.other': 'Mạng khác',
      'bot.name': 'Tên mạng',
      'bot.secret': 'Mật khẩu',
      'bot.server': 'URL máy chủ',
      'bot.show': 'Hiện',
      'bot.hide': 'Ẩn',
      'bot.connect': 'Kết nối',
      'bot.next': 'Tiếp',
      'bot.apply': 'Lưu',
      'bot.open': 'Mở',
      'bot.secured': 'Bảo mật',
      'bot.optional': 'Mật khẩu (tùy chọn)',
      'bot.space': 'Dấu cách',
      'bot.joining': 'Đang kết nối Wi-Fi…',
      'bot.writing': 'Đang lưu mạng…',
      'bot.success': 'Đã kết nối với',
      'bot.continue': 'Tiếp tục',
      'bot.password': 'Sai mật khẩu Wi-Fi',
      'bot.timeout': 'Thiết lập đã hết thời gian',
      'bot.saveFault': 'Không thể lưu mạng',
      'bot.failure': 'Thiết lập thất bại',
      'bot.retry': 'Thử lại',
      'bot.back': 'Quay lại',
      'bot.teardown': 'Đang hủy thiết lập…',
      'bot.sun': 'Chủ Nhật',
      'bot.mon': 'Thứ Hai',
      'bot.tue': 'Thứ Ba',
      'bot.wed': 'Thứ Tư',
      'bot.thu': 'Thứ Năm',
      'bot.fri': 'Thứ Sáu',
      'bot.sat': 'Thứ Bảy',
      'bot.month': 'tháng',
      decrease: 'Giảm {label}',
      increase: 'Tăng {label}',
      current: 'Hiện tại {value}',
      normalRange: 'bình thường {min}–{max}',
      sending: 'Đang gửi tới thiết bị…',
      loading: 'Đang tải',
      selectPlaceholder: 'Chọn…',
      valueNoResponse: 'Thiết bị không phản hồi · đã giữ giá trị cũ',
      valueRejected: 'Lệnh bị từ chối · đã giữ giá trị cũ',
      offlineAdjust: 'Mất kết nối · không thể điều chỉnh',
      turningOn: 'Đang bật…',
      turningOff: 'Đang tắt…',
      running: 'Đang chạy',
      off: 'Đã tắt',
      stateNoResponse: 'Thiết bị không phản hồi · đã giữ trạng thái cũ',
      stateRejected: 'Lệnh bị từ chối · đã giữ trạng thái cũ',
      'status.ok': 'Hoạt động bình thường',
      'status.warning': 'Cảnh báo',
      'status.critical': 'Lỗi',
      'status.info': 'Thông tin',
      'status.offline': 'Mất kết nối',
      'status.stale': 'Dữ liệu cũ',
      trendSummary: 'Xu hướng: thấp {low}, cao {high}, hiện tại {now}',
      trendNoData: 'Xu hướng: chưa có dữ liệu',
      navigation: 'Chính',
      'nav.home': 'Trang chủ',
      'nav.alarms': 'Cảnh báo',
      'nav.devices': 'Thiết bị',
      'nav.settings': 'Cài đặt',
      navWithCount: '{label}, {count}',
      cancel: 'Hủy',
      close: 'Đóng',
      acknowledge: 'Xác nhận',
      'level.critical': 'Nghiêm trọng',
      'level.warning': 'Cảnh báo',
      'level.info': 'Thông tin',
      'event.raised': 'Phát sinh',
      'event.acknowledged': 'Đã xác nhận',
      'event.cleared': 'Đã bình thường lại',
      view: 'Xem',
      alarmCount: '{n} cảnh báo',
      ofTotal: '{i}/{n}',
      backToNormalAt: 'Bình thường lại lúc {time}',
      acknowledgedAt: 'Đã xác nhận {time}',
      eventHistory: 'Lịch sử sự kiện',
      noEvents: 'Chưa có sự kiện',
      'connection.online': 'Đã kết nối',
      'connection.reconnecting': 'Đang kết nối lại…',
      'connection.offline': 'Mất kết nối',
      'connection.offlineSince': 'Mất kết nối từ {time}',
      'connection.alarmTitle': 'Bảng điều khiển mất kết nối: các điều khiển bị khoá',
      'connection.alarmBody': 'Bảng điều khiển không kết nối được bộ điều khiển và vẫn đang thử lại. Giá trị và cảnh báo trên màn hình là lúc {time}.',
      'connection.source': 'Mạng',
      alarmIndicator: '{n} cảnh báo, {level}',
      back: 'Quay lại',
      tryAgain: 'Thử lại',
      'area.critical.one': '{n} cảnh báo nghiêm trọng',
      'area.critical.other': '{n} cảnh báo nghiêm trọng',
      'area.warning.one': '{n} cảnh báo',
      'area.warning.other': '{n} cảnh báo',
      'home.empty.title': 'Chưa có khu vực nào',
      'home.empty.body': 'Thêm khu vực trong phần cài đặt bộ điều khiển.',
      'home.error.title': 'Không đọc được cấu hình',
      'home.error.body': 'Lần thử gần nhất {time}. Màn hình vẫn đang thử lại.',
      'alarms.active': 'Đang có',
      'alarms.none': 'Không có cảnh báo nào',
      'idle.wake': 'Đánh thức màn hình',
      'idle.activeAlarms.other': '{n} cảnh báo đang có',
      'idle.alarmSummary': '{count} · {level}',
      waitingAck: 'Đã bình thường lại, chờ xác nhận',
      'settings.display': 'Hiển thị',
      'settings.theme': 'Giao diện',
      'settings.theme.dark': 'Tối',
      'settings.theme.light': 'Sáng',
      'settings.language': 'Ngôn ngữ',
      'settings.brightness': 'Độ sáng',
      'settings.network': 'Mạng',
      'settings.wifi': 'Wi-Fi',
      'settings.controller': 'Bộ điều khiển',
      'settings.system': 'Hệ thống',
      'settings.update': 'Cập nhật phần mềm',
      'settings.updateAvailable': 'Đã có phiên bản {v}',
      'settings.install': 'Cài đặt',
      'settings.downloading': 'Đang tải bản cập nhật',
      'settings.upToDate': 'Đã là bản mới nhất',
      'settings.version': 'Phiên bản',
      'settings.updateFailed': 'Tải về không thành công',
      'lang.en': 'English',
      'lang.vi': 'Tiếng Việt',
      showPassword: 'Hiện mật khẩu',
      hidePassword: 'Ẩn mật khẩu',
      clearText: 'Xoá',
      keyboard: 'Bàn phím',
      'key.shift': 'Viết hoa',
      'key.capsLock': 'Khoá viết hoa',
      'key.delete': 'Xoá',
      'key.space': 'Dấu cách',
      'key.symbols': 'Số và ký hiệu',
      'key.more': 'Thêm ký hiệu',
      'key.letters': 'Chữ cái',
      'key.done': 'Xong',
      'key.decimal': 'Dấu thập phân',
      'calendar.prev': 'Tháng trước',
      'calendar.next': 'Tháng sau',
      'calendar.marked': 'có lịch',
      'qr.label': 'Mã QR',
      'qr.loading': 'Đang tạo mã',
      'qr.expired': 'Mã này đã hết hạn',
      'qr.refresh': 'Mã mới',
    },
  };
  const locale = () => document.documentElement.lang || 'en';
  function t(key, vars = {}) {
    const table = MESSAGES[locale().slice(0, 2)] || MESSAGES.en;
    const text = table[key] ?? MESSAGES.en[key] ?? key;
    return text.replace(/\{(\w+)\}/g, (_, name) => (vars[name] ?? ''));
  }
  /** Locale-aware number (decimal separator, grouping). Never hard-code "," or ".". */
  const num = (value, decimals = 0) =>
    new Intl.NumberFormat(locale(), { minimumFractionDigits: decimals, maximumFractionDigits: decimals }).format(value);

  // ------------------------------------------------------------- Button
  function button({ variant = 'primary', size = 'md', state = 'default', label, icon: glyph, ariaLabel, onClick } = {}) {
    const classes = ['nn-button', `nn-button--${variant}`];
    if (size !== 'md') classes.push(`nn-button--${size}`);
    if (!label) classes.push('nn-button--icon');
    const b = el('button', {
      type: 'button',
      class: classes.join(' '),
      disabled: state === 'disabled',
      'aria-busy': state === 'loading' ? 'true' : null,
      'aria-label': label ? null : ariaLabel,
      'data-state': FORCED.includes(state) ? state : null,
      tabindex: state === 'default' ? null : '-1',
      // Loading blocks activation (playbook 6.1); the label stays in the accessibility tree.
      onclick: (e) => { if (b.getAttribute('aria-busy') !== 'true' && onClick) onClick(e); },
    });
    if (glyph) b.append(icon(glyph, 'nn-button__icon'));
    if (label) b.append(el('span', { class: 'nn-button__label', text: label }));
    b.append(el('span', { class: 'nn-button__spinner', 'aria-hidden': 'true' }));
    return b;
  }

  // ------------------------------------------------------------- Toggle
  /** onToggle(next, el) handles the change (e.g. NN.command). Without it, the toggle flips locally. */
  function toggle({ checked = false, state = 'default', label, onToggle } = {}) {
    const t = el('button', {
      type: 'button',
      class: 'nn-toggle',
      role: 'switch',
      'aria-checked': String(checked),
      'aria-label': label,
      'aria-busy': state === 'pending' ? 'true' : null,
      disabled: state === 'disabled',
      'data-state': FORCED.includes(state) ? state : null,
      tabindex: state === 'default' ? null : '-1',
    }, el('span', { class: 'nn-toggle__track' }, el('span', { class: 'nn-toggle__thumb' })));
    t.addEventListener('click', (e) => {
      e.stopPropagation();
      if (t.disabled || t.getAttribute('aria-busy') === 'true') return;
      const next = t.getAttribute('aria-checked') !== 'true';
      if (onToggle) onToggle(next, t);
      else t.setAttribute('aria-checked', String(next));
    });
    return t;
  }

  // ------------------------------------------------------------- Checkbox (RFC 011)
  /**
   * checked: true | false | 'mixed'. A tap flips it at once (mixed -> checked) and calls onChange(next, el):
   * a form or filter choice, never a device command (that is the Toggle). root.setChecked(v) sets it from outside.
   */
  function checkbox({ checked = false, label, ariaLabel, state = 'default', onChange } = {}) {
    const mark = icon('check', 'nn-checkbox__mark');
    const root = el('button', {
      type: 'button',
      class: 'nn-checkbox',
      role: 'checkbox',
      'aria-label': label ? null : ariaLabel || null,
      disabled: state === 'disabled',
      'data-state': FORCED.includes(state) ? state : null,
      tabindex: state === 'default' || state === 'disabled' ? null : '-1',
    },
    el('span', { class: 'nn-checkbox__control' }, el('span', { class: 'nn-checkbox__box' }, mark)),
    label ? el('span', { class: 'nn-checkbox__label', text: label }) : '');
    root.setChecked = (v) => {
      root.setAttribute('aria-checked', v === 'mixed' ? 'mixed' : String(Boolean(v)));
      mark.textContent = v === 'mixed' ? 'remove' : 'check';
      return root;
    };
    root.isChecked = () => root.getAttribute('aria-checked') === 'true';
    root.addEventListener('click', (e) => {
      e.stopPropagation();
      if (root.disabled) return;
      const next = !root.isChecked();
      root.setChecked(next);
      if (onChange) onChange(next, root);
    });
    return root.setChecked(checked);
  }

  // ------------------------------------------------------------- Slider
  function slider({ min = 0, max = 100, step = 1, value = 50, normal, label, unit = '', state = 'default', onInput, onChange } = {}) {
    const fill = el('span', { class: 'nn-slider__fill' });
    const track = el('span', { class: 'nn-slider__track' }, fill);
    if (normal) {
      const [a, b] = normal;
      const pct = (v) => ((v - min) / (max - min)) * 100;
      track.append(el('span', { class: 'nn-slider__range', style: `left:${pct(a)}%; width:${pct(b) - pct(a)}%` }));
    }
    const thumb = el('span', { class: 'nn-slider__thumb' });
    const disabled = state === 'disabled';
    const root = el('div', {
      class: 'nn-slider',
      role: 'slider',
      tabindex: disabled ? null : '0',
      'aria-label': label,
      'aria-valuemin': min,
      'aria-valuemax': max,
      'aria-disabled': disabled ? 'true' : null,
      'data-state': FORCED.includes(state) ? state : null,
    }, track, thumb);

    let current = value;
    const stepDecimals = (String(step).split('.')[1] || '').length;
    // Round to the step's precision so 0.1 steps never leak float noise (0.30000000000000004).
    const clamp = (v) => Number(Math.min(max, Math.max(min, Math.round(v / step) * step)).toFixed(stepDecimals));
    function set(v, emit) {
      current = clamp(v);
      const pct = ((current - min) / (max - min)) * 100;
      root.style.setProperty('--_pct', `${pct}%`);
      // thumb is positioned relative to the root; map track % into root coordinates
      thumb.style.left = `calc(var(--nn-slider-thumb-size) / 2 + (100% - var(--nn-slider-thumb-size)) * ${pct / 100})`;
      root.setAttribute('aria-valuenow', current);
      root.setAttribute('aria-valuetext', `${num(current, stepDecimals)}${unit}`);
      if (emit && onInput) onInput(current);
    }
    set(value, false);
    root.setValue = (v) => set(v, false);
    root.getValue = () => current;

    if (!disabled) {
      const fromPointer = (e) => {
        const r = track.getBoundingClientRect();
        return min + ((e.clientX - r.left) / r.width) * (max - min);
      };
      root.addEventListener('pointerdown', (e) => {
        root.setPointerCapture(e.pointerId);
        root.dataset.state = 'pressed';
        set(fromPointer(e), true);
      });
      root.addEventListener('pointermove', (e) => {
        if (root.dataset.state === 'pressed') set(fromPointer(e), true);
      });
      const release = () => {
        if (root.dataset.state !== 'pressed') return;
        delete root.dataset.state;
        if (onChange) onChange(current);
      };
      root.addEventListener('pointerup', release);
      root.addEventListener('pointercancel', release);
      root.addEventListener('keydown', (e) => {
        const big = (max - min) / 10;
        const map = { ArrowRight: step, ArrowUp: step, ArrowLeft: -step, ArrowDown: -step, PageUp: big, PageDown: -big };
        if (e.key in map) set(current + map[e.key], true);
        else if (e.key === 'Home') set(min, true);
        else if (e.key === 'End') set(max, true);
        else return;
        e.preventDefault();
        if (onChange) onChange(current);
      });
    }
    return root;
  }

  // ------------------------------------------------------------- Setpoint
  /** Stepper for a target value, with the reported reading and normal range as context. */
  function setpoint({ label, value, min, max, step = 0.5, unit = '', decimals = 1, current, normal, state = 'default', onCommit } = {}) {
    let desired = value;
    const valueEl = el('p', { class: 'nn-setpoint__value', 'aria-live': 'polite', 'aria-atomic': 'true' });
    const meta = el('p', { class: 'nn-setpoint__meta', 'aria-live': 'polite' });
    const disabled = state === 'disabled';
    const dec = button({ variant: 'secondary', size: 'lg', icon: 'remove', ariaLabel: t('decrease', { label }), state: disabled ? 'disabled' : 'default' });
    const inc = button({ variant: 'secondary', size: 'lg', icon: 'add', ariaLabel: t('increase', { label }), state: disabled ? 'disabled' : 'default' });
    const root = el('div', { class: 'nn-setpoint', role: 'group', 'aria-label': label, 'aria-disabled': disabled ? 'true' : null },
      el('p', { class: 'nn-setpoint__label', text: label }),
      el('div', { class: 'nn-setpoint__row' }, dec, valueEl, inc),
      meta);

    const fmt = (v) => num(v, decimals);
    const context = () => [
      current !== undefined && t('current', { value: `${fmt(current)}${unit}` }),
      normal && t('normalRange', { min: fmt(normal[0]), max: `${fmt(normal[1])}${unit}` }),
    ].filter(Boolean).join(' · ');
    const isOff = () => root.getAttribute('aria-disabled') === 'true';

    function render() {
      valueEl.replaceChildren(fmt(desired), el('span', { class: 'nn-setpoint__unit', text: unit }));
      const off = isOff();
      dec.disabled = off || desired <= min;
      inc.disabled = off || desired >= max;
    }
    root.setMeta = (text) => { meta.textContent = text; };
    root.setPending = (on) => { if (on) root.setAttribute('aria-busy', 'true'); else root.removeAttribute('aria-busy'); };
    root.setError = (msg) => { if (msg) root.dataset.error = ''; else delete root.dataset.error; root.setMeta(msg || context()); };
    root.setValue = (v) => { desired = v; render(); };
    root.getValue = () => desired;
    root.setCurrent = (v) => { current = v; if (!root.hasAttribute('aria-busy') && !('error' in root.dataset)) root.setMeta(context()); };

    let timer = null;
    const nudge = (delta) => {
      if (isOff()) return;
      desired = Math.min(max, Math.max(min, Math.round((desired + delta) / step) * step));
      render();
      root.setError(null);
      clearTimeout(timer);
      // debounce: send one command after the user stops tapping
      timer = setTimeout(() => onCommit && onCommit(desired, root), 600);
    };
    dec.addEventListener('click', () => nudge(-step));
    inc.addEventListener('click', () => nudge(step));

    root.setDisabled = (on) => {
      if (on) root.setAttribute('aria-disabled', 'true'); else root.removeAttribute('aria-disabled');
      render();
      root.setMeta(on ? t('offlineAdjust') : context());
      return root;
    };

    render();
    if (state === 'pending') { root.setPending(true); root.setMeta(t('sending')); }
    else if (state === 'error') root.setError(t('valueNoResponse'));
    else if (disabled) root.setMeta(t('offlineAdjust'));
    else root.setMeta(context());
    return root;
  }

  /**
   * Shared desired/reported command statechart for target-value widgets (Setpoint, Arc dial; playbook §6.2):
   *   commit(desired) -> pending + sending -> ack (keep desired) | error/timeout (revert + error) | offline (revert + disable).
   */
  function bindSetpoint(widget, { getOutcome, onAck, onError } = {}) {
    let seq = 0;
    let applied = widget.getValue();
    return (desired) => {
      if (widget.getAttribute('aria-disabled') === 'true') return;
      const outcome = getOutcome ? getOutcome() : 'ack';
      const mine = ++seq;
      widget.setPending(true);
      widget.setError(null);
      widget.setMeta(t('sending'));
      const onReject = (reason) => {
        if (mine !== seq) return;
        widget.setPending(false);
        widget.setValue(applied);
        if (reason === 'offline') {
          widget.setError(null);
          if (widget.setDisabled) widget.setDisabled(true);
        } else {
          widget.setError(t(reason === 'timeout' ? 'valueNoResponse' : 'valueRejected'));
        }
        if (onError) onError(reason, widget);
      };
      if (outcome === 'offline') {
        onReject('offline');
        return;
      }
      command(outcome)
        .then(() => {
          if (mine !== seq) return;
          applied = desired;
          widget.setPending(false);
          widget.setError(null);
          if (onAck) onAck(desired, widget);
        })
        .catch(onReject);
    };
  }

  // ------------------------------------------------------------- Stepper (RFC 012)
  /**
   * A local number in steps (a setting, a form field): onChange(value, el) on every tap; no device command
   * (a device target is the Setpoint). format(v) returns the words for a value (default: NN.num with decimals).
   * root.setValue(v), root.getValue(), root.setDisabled(on).
   */
  function stepper({ label, value = 0, min = 0, max = 100, step = 1, decimals = 0, unit = '', format, disabled = false, onChange } = {}) {
    const fmt = format || ((v) => num(v, decimals));
    const valueEl = el('p', { class: 'nn-stepper__value', 'aria-live': 'polite', 'aria-atomic': 'true' });
    const dec = button({ variant: 'secondary', icon: 'remove', ariaLabel: t('decrease', { label }) });
    const inc = button({ variant: 'secondary', icon: 'add', ariaLabel: t('increase', { label }) });
    const root = el('div', { class: 'nn-stepper', role: 'group', 'aria-label': label }, dec, valueEl, inc);
    // One width for the whole range, so the buttons never move.
    root.style.setProperty('--_chars', String(Math.max(fmt(min).length, fmt(max).length)));
    let current = value;
    const off = () => root.getAttribute('aria-disabled') === 'true';
    function render() {
      valueEl.replaceChildren(el('span', { class: 'nn-stepper__number', text: fmt(current) }), unit ? el('span', { class: 'nn-stepper__unit', text: unit }) : '');
      dec.disabled = off() || current <= min;
      inc.disabled = off() || current >= max;
    }
    const stepDecimals = (String(step).split('.')[1] || '').length;
    const nudge = (delta) => {
      if (off()) return;
      const next = Number(Math.min(max, Math.max(min, Math.round((current + delta) / step) * step)).toFixed(stepDecimals));
      if (next === current) return;
      current = next;
      render();
      if (onChange) onChange(current, root);
    };
    dec.addEventListener('click', () => nudge(-step));
    inc.addEventListener('click', () => nudge(step));
    root.setValue = (v) => { current = v; render(); return root; };
    root.getValue = () => current;
    root.setDisabled = (on) => { if (on) root.setAttribute('aria-disabled', 'true'); else root.removeAttribute('aria-disabled'); render(); return root; };
    root.setDisabled(disabled);
    return root;
  }

  // ------------------------------------------------------------- Input (RFC 013)
  let inputSeq = 0;
  /**
   * A text field. type: 'text' | 'password' | 'number'... (password gets a show / hide action); clearable adds a
   * clear action while there is text. virtualKeyboard: inputmode=none, the screen's Keypad or Keyboard types into it.
   * onInput(value, el) on every change, onSubmit(value, el) on Enter.
   * root.control is the <input>; root.value; root.setValue(v); root.setError(message | null); root.setDisabled(on).
   */
  function input({ label, value = '', placeholder, type = 'text', icon: glyph, helper, error, clearable = false, maxLength,
    virtualKeyboard = false, state = 'default', autocomplete = 'off', onInput, onSubmit } = {}) {
    const id = `nn-input-${++inputSeq}`;
    const control = el('input', {
      class: 'nn-input__control', id, type, value, placeholder: placeholder || null, maxlength: maxLength || null,
      inputmode: virtualKeyboard ? 'none' : null, autocomplete, spellcheck: 'false',
      disabled: state === 'disabled', 'aria-describedby': `${id}-message`,
    });
    const field = el('div', { class: 'nn-input__field' }, glyph ? icon(glyph, 'nn-input__icon') : '', control);
    const message = el('p', { class: 'nn-input__message', id: `${id}-message`, 'aria-live': 'polite' });
    const root = el('div', { class: 'nn-input', 'data-state': FORCED.includes(state) ? state : null },
      label ? el('label', { class: 'nn-input__label', for: id, text: label }) : '', field, message);
    root.control = control;
    // Tapping the padding or the icon focuses the control too.
    field.addEventListener('pointerdown', (e) => { if (e.target === field || e.target.classList.contains('nn-input__icon')) { e.preventDefault(); control.focus(); } });

    let action = null;
    if (type === 'password') {
      const glyphEl = icon('visibility', '');
      action = el('button', { type: 'button', class: 'nn-input__action', 'aria-pressed': 'false', 'aria-label': t('showPassword') }, glyphEl);
      action.addEventListener('click', () => {
        const shown = control.type === 'password';
        control.type = shown ? 'text' : 'password';
        action.setAttribute('aria-pressed', String(shown));
        action.setAttribute('aria-label', t(shown ? 'hidePassword' : 'showPassword'));
        glyphEl.textContent = shown ? 'visibility_off' : 'visibility';
      });
    } else if (clearable) {
      action = el('button', { type: 'button', class: 'nn-input__action', 'aria-label': t('clearText') }, icon('close', ''));
      action.addEventListener('click', () => { root.setValue(''); control.focus(); if (onInput) onInput('', root); });
    }
    if (action) {
      action.disabled = control.disabled;
      field.append(action);
    }
    const sync = () => { if (clearable && action) action.hidden = control.value === ''; };

    function showMessage() {
      const err = root.dataset.status === 'error';
      const text = err ? root.errorText : helper;
      message.replaceChildren(err ? icon('error', 'nn-input__message-icon') : '', text || '');
      message.hidden = !text;
    }
    control.addEventListener('input', () => { sync(); if (onInput) onInput(control.value, root); });
    control.addEventListener('keydown', (e) => { if (e.key === 'Enter' && onSubmit) onSubmit(control.value, root); });
    root.setValue = (v) => { control.value = v; sync(); return root; };
    root.setError = (msg) => {
      root.errorText = msg || '';
      if (msg) { root.dataset.status = 'error'; control.setAttribute('aria-invalid', 'true'); }
      else { delete root.dataset.status; control.removeAttribute('aria-invalid'); }
      showMessage();
      return root;
    };
    root.setDisabled = (on) => { control.disabled = on; if (action) action.disabled = on; return root; };
    Object.defineProperty(root, 'value', { get: () => control.value });
    sync();
    root.setError(error || null);
    return root;
  }

  // ------------------------------------------------------------- Keyboard (RFC 014)
  // Text pages: rows of keys; a key is a character, or [kind, ...] for the special keys. Together the three pages
  // hold every printable ASCII character (a Wi-Fi password can use any of them).
  const KEY_PAGES = {
    letters: [['qwertyuiop'], ['asdfghjkl', 'inset'], ['SHIFT', 'zxcvbnm', 'DELETE'], ['SYMBOLS', ',', 'SPACE', '.', 'DONE']],
    symbols: [['1234567890'], ['@#$%&-+()', 'inset'], ['MORE', '*"\':;!?', 'DELETE'], ['LETTERS', ',', 'SPACE', '.', 'DONE']],
    more: [['~`|\\{}[]<>'], ['^_=/', 'inset'], ['SYMBOLS', '', 'DELETE'], ['LETTERS', ',', 'SPACE', '.', 'DONE']],
  };
  const LOCK_WINDOW = 400; // ms: a second tap on shift within this locks capitals
  /**
   * The on-screen keyboard. layout: 'text' | 'numeric' (the keypad; decimal adds the locale's separator).
   * target: an NN.input (or an <input>); setTarget(t) moves it. Keys never take the focus.
   * onDone(value) on Done (text layout); the Input also gets Enter (its onSubmit).
   */
  function keyboard({ layout = 'text', target, decimal = false, label = t('keyboard'), doneLabel = t('key.done'), state = 'default', onDone } = {}) {
    const root = el('div', { class: `nn-keyboard${layout === 'numeric' ? ' nn-keyboard--numeric' : ''}`, role: 'group', 'aria-label': label });
    let ctrl = null;
    let page = 'letters';
    let shift = 'off'; // off | once | lock
    let lastShift = 0;
    root.setTarget = (tg) => { ctrl = tg && tg.control ? tg.control : tg || null; return root; };
    root.setTarget(target);

    const fire = () => ctrl.dispatchEvent(new Event('input', { bubbles: true }));
    function type(ch) {
      if (!ctrl || ctrl.disabled) return;
      const start = ctrl.selectionStart ?? ctrl.value.length;
      const end = ctrl.selectionEnd ?? start;
      if (ctrl.maxLength > 0 && ctrl.value.length - (end - start) + ch.length > ctrl.maxLength) return;
      ctrl.setRangeText(ch, start, end, 'end');
      fire();
      if (shift === 'once') { shift = 'off'; render(); }
    }
    function erase() {
      if (!ctrl || ctrl.disabled) return;
      const start = ctrl.selectionStart ?? ctrl.value.length;
      const end = ctrl.selectionEnd ?? start;
      if (start === end && start === 0) return;
      ctrl.setRangeText('', start === end ? start - 1 : start, end, 'end');
      fire();
    }
    function done() {
      if (!ctrl) return;
      ctrl.dispatchEvent(new KeyboardEvent('keydown', { key: 'Enter', bubbles: true }));
      if (onDone) onDone(ctrl.value);
    }
    function pressShift() {
      const now = Date.now();
      shift = shift === 'off' ? 'once' : shift === 'once' && now - lastShift < LOCK_WINDOW ? 'lock' : 'off';
      lastShift = now;
      render();
    }

    const forced = FORCED.includes(state) ? state : null;
    let forcedDone = false;
    function key(content, { mod = '', aria, pressed, run, disabled = false } = {}) {
      const b = el('button', {
        type: 'button', tabindex: '-1', class: `nn-keyboard__key${mod ? ` nn-keyboard__key--${mod}` : ''}`,
        'aria-label': aria || null, 'aria-pressed': pressed === undefined ? null : String(pressed), disabled: disabled || state === 'disabled',
        'data-state': forced && !forcedDone ? forced : null,
      }, content instanceof Node ? content : el('span', { text: content }));
      if (forced) forcedDone = true; // the specimen forces the state on the first key only
      // Keep the focus (and the caret) in the Input.
      b.addEventListener('pointerdown', (e) => e.preventDefault());
      b.addEventListener('mousedown', (e) => e.preventDefault());
      b.addEventListener('click', () => run());
      return b;
    }
    const glyph = (name) => icon(name, '');
    const special = {
      SHIFT: () => key(glyph(shift === 'lock' ? 'keyboard_capslock' : 'shift'), { mod: 'wide', aria: t(shift === 'lock' ? 'key.capsLock' : 'key.shift'), pressed: shift !== 'off', run: pressShift }),
      DELETE: () => key(glyph('backspace'), { mod: 'wide', aria: t('key.delete'), run: erase }),
      SYMBOLS: () => key('?123', { mod: 'wide', aria: t('key.symbols'), run: () => { page = 'symbols'; render(); } }),
      MORE: () => key('=\\<', { mod: 'wide', aria: t('key.more'), run: () => { page = 'more'; render(); } }),
      LETTERS: () => key('ABC', { mod: 'wide', aria: t('key.letters'), run: () => { page = 'letters'; render(); } }),
      SPACE: () => key(glyph('space_bar'), { mod: 'space', aria: t('key.space'), run: () => type(' ') }),
      DONE: () => key(doneLabel, { mod: 'primary', run: done }),
    };
    const ACTION = new Set(['SHIFT', 'DELETE', 'SYMBOLS', 'MORE', 'LETTERS']);
    function render() {
      forcedDone = false;
      if (layout === 'numeric') {
        const sep = num(1.5, 1).replace(/\d/g, '');
        const digits = (s) => [...s].map((d) => key(d, { run: () => type(d) }));
        root.replaceChildren(
          el('div', { class: 'nn-keyboard__row' }, ...digits('123')),
          el('div', { class: 'nn-keyboard__row' }, ...digits('456')),
          el('div', { class: 'nn-keyboard__row' }, ...digits('789')),
          el('div', { class: 'nn-keyboard__row' },
            decimal ? key(sep, { mod: 'action', aria: t('key.decimal'), run: () => type(sep) }) : el('span', { class: 'nn-keyboard__spacer' }),
            ...digits('0'),
            key(glyph('backspace'), { mod: 'action', aria: t('key.delete'), run: erase })));
        return;
      }
      const upper = page === 'letters' && shift !== 'off';
      root.replaceChildren(...KEY_PAGES[page].map((row) => {
        const inset = row[row.length - 1] === 'inset';
        const keys = (inset ? row.slice(0, -1) : row).flatMap((part) => {
          if (special[part]) {
            const k = special[part]();
            if (ACTION.has(part)) k.classList.add('nn-keyboard__key--action');
            return [k];
          }
          return [...part].map((ch) => {
            const out = upper ? ch.toUpperCase() : ch;
            return key(out, { run: () => type(out) });
          });
        });
        return el('div', { class: `nn-keyboard__row${inset ? ' nn-keyboard__row--inset' : ''}` }, ...keys);
      }));
    }
    root.setPage = (p) => { page = p; render(); return root; };
    root.setShift = (s) => { shift = s; render(); return root; };
    render();
    return root;
  }

  // ------------------------------------------------------------- List / ListItem
  function list({ header, items = [] } = {}) {
    // Rows live in a role=list wrapper; button rows get a role=listitem wrapper (display: contents).
    const rows = items.map((item) => (item.getAttribute('role') === 'listitem' ? item : el('div', { class: 'nn-list__row', role: 'listitem' }, item)));
    return el('div', { class: 'nn-list' },
      header ? el('p', { class: 'nn-list__header', text: header }) : '',
      el('div', { class: 'nn-list__items', role: 'list', 'aria-label': header || null }, ...rows));
  }

  const LIST_STATUS = ['warning', 'critical', 'info', 'offline'];
  function listItem({ icon: glyph, title, subtitle, trailing, status, interactive = false, chevron = interactive, disabled = false, state = 'default', onClick } = {}) {
    const children = [];
    if (glyph) children.push(icon(glyph, 'nn-list-item__leading'));
    children.push(el('span', { class: 'nn-list-item__content' },
      el('span', { class: 'nn-list-item__title', text: title }),
      subtitle ? el('span', { class: 'nn-list-item__subtitle', text: subtitle }) : ''));
    const trail = [];
    if (trailing !== undefined && trailing !== null) trail.push(trailing instanceof Node ? trailing : el('span', { text: trailing }));
    if (chevron) trail.push(icon('chevron_right', ''));
    if (trail.length) children.push(el('span', { class: 'nn-list-item__trailing' }, ...trail));

    return el(interactive ? 'button' : 'div', {
      type: interactive ? 'button' : null,
      role: interactive ? null : 'listitem',
      class: `nn-list-item${interactive ? ' nn-list-item--interactive' : ''}`,
      'data-status': LIST_STATUS.includes(status) ? status : null,
      'aria-disabled': disabled ? 'true' : null,
      'data-state': FORCED.includes(state) ? state : null,
      tabindex: interactive && state !== 'default' ? '-1' : null,
      onclick: interactive && !disabled ? onClick : null,
    }, ...children);
  }

  // ------------------------------------------------------------- Progress / Spinner / Skeleton (RFC 006)
  /** value: 0..1, or null for indeterminate. valueText: words for the value (default: the percentage). */
  function progress({ label, value = null, valueText, status } = {}) {
    const labelEl = el('span', { class: 'nn-progress__label' });
    const valueEl = el('span', { class: 'nn-progress__value' });
    const root = el('div', { class: 'nn-progress', role: 'progressbar', 'aria-valuemin': '0', 'aria-valuemax': '100' },
      el('div', { class: 'nn-progress__header' }, labelEl, valueEl),
      el('div', { class: 'nn-progress__track' }, el('div', { class: 'nn-progress__fill' })));
    const percent = (v) => new Intl.NumberFormat(locale(), { style: 'percent', maximumFractionDigits: 0 }).format(v);
    root.set = (next = {}) => {
      if ('label' in next) label = next.label;
      if ('value' in next) value = next.value;
      if ('valueText' in next) valueText = next.valueText;
      if ('status' in next) status = next.status;
      const known = typeof value === 'number';
      const clamped = known ? Math.min(1, Math.max(0, value)) : 0;
      labelEl.textContent = label || '';
      const words = valueText ?? (known ? percent(clamped) : '');
      valueEl.textContent = words;
      root.firstChild.hidden = !label && !words;
      root.style.setProperty('--_value', String(clamped));
      if (known) root.setAttribute('aria-valuenow', String(Math.round(clamped * 100)));
      else root.removeAttribute('aria-valuenow');
      if (words) root.setAttribute('aria-valuetext', words); else root.removeAttribute('aria-valuetext');
      if (label) root.setAttribute('aria-label', label); else root.removeAttribute('aria-label');
      if (status === 'error') root.dataset.status = 'error'; else delete root.dataset.status;
      return root;
    };
    return root.set({});
  }

  function spinner({ size = 'md', label = t('loading'), decorative = false } = {}) {
    return el('span', {
      class: `nn-spinner nn-spinner--${['sm', 'md', 'lg'].includes(size) ? size : 'md'}`,
      role: decorative ? null : 'status',
      'aria-label': decorative ? null : label,
      'aria-hidden': decorative ? 'true' : null,
    });
  }

  /** shape: text | block | circle; size (text only): caption | body | title | headline | display; lines > 1 returns a fragment. */
  function skeleton({ shape = 'text', size = 'body', lines = 1 } = {}) {
    const one = () => el('span', {
      class: `nn-skeleton nn-skeleton--${shape}${shape === 'text' ? ` nn-skeleton--${size}` : ''}`,
      'aria-hidden': 'true',
    });
    if (shape !== 'text' || lines <= 1) return one();
    // Several lines: a fragment, appended into the caller's own container (the last line is the short one).
    const lines_ = document.createDocumentFragment();
    for (let i = 0; i < lines; i++) lines_.append(one());
    return lines_;
  }

  // ------------------------------------------------------------- Badge / StatusDot (RFC 007)
  /** count (a number, max default 99) or text; returns null for a count of zero. */
  function badge({ count, text, tone = 'neutral', max = 99, label } = {}) {
    if (typeof count === 'number' && count <= 0) return null;
    const words = typeof count === 'number' ? (count > max ? `${num(max, 0)}+` : num(count, 0)) : text;
    return el('span', {
      class: `nn-badge nn-badge--${['neutral', 'accent', 'critical'].includes(tone) ? tone : 'neutral'}`,
      'aria-label': label || null,
      role: label ? 'img' : null,
      text: words,
    });
  }

  function statusDot({ status = 'ok', label, wrap = false } = {}) {
    return el('span', { class: `nn-status-dot${wrap ? ' nn-status-dot--wrap' : ''}`, 'data-status': status },
      el('span', { class: 'nn-status-dot__dot', 'aria-hidden': 'true' }),
      el('span', { class: 'nn-status-dot__label', text: label }));
  }

  // ------------------------------------------------------------- EmptyState (RFC 008)
  /** kind: empty | error | loading. action: { label, onClick } (one at most; none when loading). */
  function emptyState({ kind = 'empty', icon: glyph, title, body, action } = {}) {
    const k = ['empty', 'error', 'loading'].includes(kind) ? kind : 'empty';
    const iconEl = k === 'loading'
      ? el('span', { class: 'nn-empty-state__icon' }, spinner({ size: 'lg', decorative: true }))
      : icon(glyph || (k === 'error' ? 'error' : 'inbox'), 'nn-empty-state__icon');
    return el('div', {
      class: 'nn-empty-state',
      role: k === 'error' ? 'alert' : 'status',
      'data-status': k === 'error' ? 'error' : null,
      'aria-busy': k === 'loading' ? 'true' : null,
    },
      iconEl,
      el('p', { class: 'nn-empty-state__title', text: title }),
      body ? el('p', { class: 'nn-empty-state__body', text: body }) : '',
      action && k !== 'loading' ? el('div', { class: 'nn-empty-state__action' }, button({ variant: 'secondary', label: action.label, onClick: action.onClick })) : '');
  }

  // ------------------------------------------------------------- SegmentedControl (RFC 009)
  /**
   * options: [{ value, label, icon, ariaLabel, disabled }]. onChange(value, root) on a tap or an arrow key.
   * root.setValue(v) sets the reported choice; root.setPending(v) shows v as the desired choice with a spinner.
   */
  function segmented({ label, options = [], value, fill = false, disabled = false, onChange } = {}) {
    const root = el('div', {
      class: `nn-segmented${fill ? ' nn-segmented--fill' : ''}`,
      role: 'radiogroup',
      'aria-label': label || null,
      'aria-disabled': disabled ? 'true' : null,
    });
    let reported = value;
    let pending = null;
    const buttons = options.map((o) => {
      const b = el('button', {
        type: 'button', class: 'nn-segmented__option', role: 'radio',
        'aria-label': o.label ? null : o.ariaLabel || null,
        disabled: o.disabled || null,
        'data-value': String(o.value),
      },
      o.icon ? icon(o.icon, 'nn-segmented__icon') : '',
      o.label ? el('span', { class: 'nn-segmented__label', text: o.label }) : '');
      b.addEventListener('click', () => pick(o.value));
      b.addEventListener('keydown', (e) => {
        const step = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[e.key];
        if (!step) return;
        e.preventDefault();
        const live = options.filter((x) => !x.disabled);
        const at = live.findIndex((x) => x.value === shown());
        const next = live[(at + step + live.length) % live.length];
        pick(next.value);
        buttons[options.indexOf(next)].focus();
      });
      return b;
    });
    root.append(...buttons);
    const shown = () => (pending ?? reported);
    function render() {
      buttons.forEach((b, i) => {
        const on = options[i].value === shown();
        b.setAttribute('aria-checked', String(on));
        b.tabIndex = on ? 0 : -1;
        if (pending !== null && options[i].value === pending) b.setAttribute('aria-busy', 'true');
        else b.removeAttribute('aria-busy');
      });
    }
    function pick(v) {
      if (root.getAttribute('aria-disabled') === 'true' || v === shown()) return;
      if (onChange) onChange(v, root);
      else { reported = v; render(); }
    }
    root.setValue = (v) => { reported = v; pending = null; render(); return root; };
    root.setPending = (v) => { pending = v; render(); return root; };
    root.setDisabled = (on) => { if (on) root.setAttribute('aria-disabled', 'true'); else root.removeAttribute('aria-disabled'); return root; };
    Object.defineProperty(root, 'value', { get: () => reported });
    render();
    return root;
  }

  /** Desired/reported for a choice widget (SegmentedControl, Picker) that sends a device command (§6.2). onError(reason) says why. */
  function bindChoice(widget, { getOutcome, onAck, onError } = {}) {
    let seq = 0;
    return (next) => {
      if (widget.getAttribute('aria-disabled') === 'true') return;
      const outcome = getOutcome ? getOutcome() : 'ack';
      const mine = ++seq;
      if (widget.setError) widget.setError(null);
      widget.setPending(next);
      const onReject = (reason) => {
        if (mine !== seq) return;
        widget.setValue(widget.value);
        if (reason === 'offline') {
          if (widget.setDisabled) widget.setDisabled(true);
        } else if (widget.setError) {
          widget.setError(t(reason === 'timeout' ? 'stateNoResponse' : 'stateRejected'));
        }
        if (onError) onError(reason, widget);
      };
      if (outcome === 'offline') {
        onReject('offline');
        return;
      }
      command(outcome)
        .then(() => {
          if (mine === seq) {
            widget.setValue(next);
            if (widget.setError) widget.setError(null);
            if (onAck) onAck(next, widget);
          }
        })
        .catch(onReject);
    };
  }

  // ------------------------------------------------------------- NavRail (RFC 010)
  /**
   * items: [{ id, icon, label, badge: { count, tone, label }, disabled }]. onSelect(id) on a tap of another item;
   * onReselect(id) on a tap of the current one (the screen goes back to that destination's top, e.g. Area -> Home).
   * root.setCurrent(id); root.setBadge(id, badge | null).
   */
  function navRail({ label = t('navigation'), items = [], current, onSelect, onReselect } = {}) {
    const root = el('nav', { class: 'nn-nav-rail', 'aria-label': label });
    const byId = new Map();
    for (const item of items) {
      const indicator = el('span', { class: 'nn-nav-rail__indicator' }, icon(item.icon, 'nn-nav-rail__icon'));
      const b = el('button', { type: 'button', class: 'nn-nav-rail__item', 'data-id': item.id, disabled: item.disabled || null },
        indicator, el('span', { class: 'nn-nav-rail__label', text: item.label }));
      b.addEventListener('click', () => {
        if (item.id !== current) { if (onSelect) onSelect(item.id); } else if (onReselect) onReselect(item.id);
      });
      byId.set(item.id, { item, b, indicator });
      root.append(b);
    }
    root.setBadge = (id, props) => {
      const entry = byId.get(id);
      if (!entry) return root;
      entry.indicator.querySelector('.nn-nav-rail__badge')?.remove();
      const node = props ? badge(props) : null;
      if (node) { node.classList.add('nn-nav-rail__badge'); node.removeAttribute('role'); node.removeAttribute('aria-label'); entry.indicator.append(node); }
      const named = props && node ? t('navWithCount', { label: entry.item.label, count: props.label || node.textContent }) : null;
      if (named) entry.b.setAttribute('aria-label', named); else entry.b.removeAttribute('aria-label');
      return root;
    };
    root.setCurrent = (id) => {
      current = id;
      for (const [key, { b }] of byId) { if (key === id) b.setAttribute('aria-current', 'page'); else b.removeAttribute('aria-current'); }
      return root;
    };
    for (const item of items) if (item.badge) root.setBadge(item.id, item.badge);
    return root.setCurrent(current);
  }

  // ------------------------------------------------------------- DeviceCard
  function deviceCard({ icon: glyph, title, value, unit, status = 'ok', statusText, active = false, control = 'toggle', compact = false, pending = false, state = 'default', onToggle, onClick } = {}) {
    const interactive = control === 'chevron';
    const classes = ['nn-device-card'];
    if (compact) classes.push('nn-device-card--compact');
    if (interactive) classes.push('nn-device-card--interactive');

    // A <button> may only contain phrasing content, so an interactive card is built from spans.
    const box = interactive ? 'span' : 'div';
    const para = interactive ? 'span' : 'p';
    const header = el(box, { class: 'nn-device-card__header' }, icon(glyph, 'nn-device-card__icon'));
    let tgl = null;
    if (control === 'toggle') {
      tgl = toggle({ checked: active, label: title, state: status === 'offline' ? 'disabled' : pending ? 'pending' : 'default', onToggle });
      tgl.classList.add('nn-device-card__control');
      header.append(tgl);
    } else if (interactive) {
      header.append(icon('chevron_right', 'nn-device-card__chevron'));
    }

    const statusEl = el(para, { class: 'nn-device-card__status', 'aria-live': 'polite' });
    const valueEl = el(para, { class: 'nn-device-card__value' });

    const root = el(interactive ? 'button' : 'div', {
      type: interactive ? 'button' : null,
      class: classes.join(' '),
      'data-state': interactive && FORCED.includes(state) ? state : null,
      tabindex: interactive && state !== 'default' ? '-1' : null,
      onclick: interactive ? onClick : null,
    }, header, el(para, { class: 'nn-device-card__title', text: title }), valueEl, statusEl);

    root.update = (props) => {
      if ('status' in props) root.dataset.status = props.status;
      if ('active' in props) {
        root.dataset.active = String(props.active);
        if (tgl) tgl.setAttribute('aria-checked', String(props.active));
      }
      if ('pending' in props) {
        if (props.pending) root.setAttribute('aria-busy', 'true'); else root.removeAttribute('aria-busy');
        if (tgl) { if (props.pending) tgl.setAttribute('aria-busy', 'true'); else tgl.removeAttribute('aria-busy'); }
      }
      if (tgl && 'status' in props) tgl.disabled = props.status === 'offline';
      if ('error' in props) { if (props.error) root.dataset.error = ''; else delete root.dataset.error; }
      if ('value' in props) valueEl.replaceChildren(props.value ?? '—', props.unit ?? unit ? el('span', { class: 'nn-device-card__unit', text: props.unit ?? unit }) : '');
      if ('statusText' in props || 'status' in props) statusEl.textContent = props.statusText || t(`status.${root.dataset.status}`);
    };
    root.update({ status, active, pending, value, unit, statusText });
    root.toggleEl = tgl;
    return root;
  }

  // ------------------------------------------------------------- Arc (RFC 017)
  const ARC_START = 135;
  const ARC_SWEEP = 270;
  /**
   * 270-degree circular gauge (read-only) or dial (interactive setpoint, role="slider").
   * Drawn in real CSS pixels via ResizeObserver + display.pixel-aspect so the ring stays physically round.
   */
  function arc({ label, value, min = 0, max = 100, step = 1, decimals = 0, unit = '', normal, current,
    status = 'ok', statusText, interactive = false, state = 'default', onInput, onChange, onCommit } = {}) {
    const disabled = state === 'disabled';
    const stepDecimals = Math.max(decimals, (String(step).split('.')[1] || '').length);
    const fmt = (v) => num(v, decimals);
    const clampSnap = (v) => {
      const clamped = Math.min(max, Math.max(min, v));
      const snapped = min + Math.round((clamped - min) / step) * step;
      return Number(Math.min(max, Math.max(min, snapped)).toFixed(stepDecimals));
    };

    const trackBorder = svgEl('path', { class: 'nn-arc__track-border' });
    const track = svgEl('path', { class: 'nn-arc__track' });
    const range = svgEl('path', { class: 'nn-arc__range' });
    const fill = svgEl('path', { class: 'nn-arc__fill' });
    const marker = svgEl('line', { class: 'nn-arc__marker' });
    const svg = svgEl('svg', { class: 'nn-arc__svg', 'aria-hidden': 'true', focusable: 'false' });
    svg.append(trackBorder, track, range, fill, marker);

    const labelEl = el('p', { class: 'nn-arc__label', text: label });
    const numberEl = el('span', { class: 'nn-arc__number' });
    const unitEl = unit ? el('span', { class: 'nn-arc__unit', text: unit }) : null;
    const valueEl = el('p', { class: 'nn-arc__value', 'aria-live': interactive ? 'polite' : null }, numberEl, unitEl || '');
    const metaEl = el('p', { class: 'nn-arc__meta', 'aria-live': 'polite' });
    const center = el('div', { class: 'nn-arc__center' }, labelEl, valueEl, metaEl);
    const knob = interactive ? el('span', { class: 'nn-arc__knob' }, el('span', { class: 'nn-arc__thumb' })) : null;
    const dialEl = el('div', {
      class: 'nn-arc__dial',
      role: interactive ? 'slider' : 'meter',
      tabindex: interactive && !disabled ? '0' : null,
      'aria-label': label || null,
      'aria-valuemin': min,
      'aria-valuemax': max,
      'aria-disabled': interactive && disabled ? 'true' : null,
    }, svg, center, knob || '');

    const dec = interactive ? button({ variant: 'secondary', size: 'sm', icon: 'remove', ariaLabel: t('decrease', { label }) }) : null;
    const inc = interactive ? button({ variant: 'secondary', size: 'sm', icon: 'add', ariaLabel: t('increase', { label }) }) : null;
    const actionsEl = interactive ? el('div', { class: 'nn-arc__actions' }, dec, inc) : null;
    const feedbackEl = el('p', { class: 'nn-arc__feedback', 'aria-live': 'polite' });
    const statusEl = el('p', { class: 'nn-arc__status', 'aria-live': 'polite' });

    const root = el('div', {
      class: `nn-arc${interactive ? ' nn-arc--interactive' : ''}`,
      role: interactive ? 'group' : null,
      'aria-label': interactive ? label || null : null,
      'aria-disabled': interactive && disabled ? 'true' : null,
      'data-state': interactive && FORCED.includes(state) ? state : null,
    }, dialEl, actionsEl || '', feedbackEl, statusEl);

    const chars = Math.max(fmt(min).length, fmt(max).length);
    root.style.setProperty('--_chars', String(chars));

    let currentValue = typeof value === 'number' && Number.isFinite(value) ? (interactive ? clampSnap(value) : value) : null;
    let currentReading = typeof current === 'number' && Number.isFinite(current) ? current : null;
    let currentStatus = status;
    let currentStatusText = statusText;
    let feedbackText = null;
    let geom = null;

    const fracOf = (v) => (max > min ? Math.min(1, Math.max(0, (v - min) / (max - min))) : 0);
    const ptAt = (cx, cy, rx, ry, deg) => {
      const r = (deg * Math.PI) / 180;
      return { x: cx + rx * Math.cos(r), y: cy + ry * Math.sin(r) };
    };
    const arcD = (cx, cy, rx, ry, a0, a1) => {
      const p0 = ptAt(cx, cy, rx, ry, a0);
      const p1 = ptAt(cx, cy, rx, ry, a1);
      const large = a1 - a0 > 180 ? 1 : 0;
      return `M${p0.x.toFixed(2)} ${p0.y.toFixed(2)} A${rx.toFixed(2)} ${ry.toFixed(2)} 0 ${large} 1 ${p1.x.toFixed(2)} ${p1.y.toFixed(2)}`;
    };

    const metaDefault = () => {
      if (!interactive) return '';
      return currentReading !== null ? t('current', { value: `${fmt(currentReading)}${unit}` }) : '';
    };

    const isOff = () => root.getAttribute('aria-disabled') === 'true' || root.hasAttribute('aria-busy');

    function syncButtons() {
      if (!interactive) return;
      const off = isOff();
      dec.disabled = off || currentValue === null || currentValue <= min;
      inc.disabled = off || currentValue === null || currentValue >= max;
    }

    function syncA11y() {
      if (currentValue !== null) {
        dialEl.setAttribute('aria-valuenow', String(currentValue));
        dialEl.setAttribute('aria-valuetext', `${fmt(currentValue)}${unit}`);
      } else {
        dialEl.removeAttribute('aria-valuenow');
        dialEl.setAttribute('aria-valuetext', t('status.offline'));
      }
      syncButtons();
    }

    function renderText() {
      if (currentValue !== null) {
        numberEl.textContent = fmt(currentValue);
        if (unitEl) unitEl.hidden = false;
      } else {
        numberEl.textContent = '—';
        if (unitEl) unitEl.hidden = true;
      }
      const mText = metaDefault();
      metaEl.textContent = mText;
      metaEl.hidden = !mText;
      feedbackEl.textContent = feedbackText || '';
      feedbackEl.hidden = !feedbackText;
      syncA11y();
    }

    function draw() {
      const W = dialEl.clientWidth;
      const H = dialEl.clientHeight;
      if (!(W > 0 && H > 0)) return;
      svg.setAttribute('viewBox', `0 0 ${W} ${H}`);

      const cs = getComputedStyle(root);
      const hitArea = parseFloat(cs.getPropertyValue('--nn-arc-hit-area')) || 48;
      const trackW = parseFloat(cs.getPropertyValue('--nn-arc-track-width')) || 8;
      const borderW = parseFloat(cs.getPropertyValue('--nn-stroke-border')) || 1;
      const aspect = parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--nn-display-pixel-aspect')) || 1;
      const cx = W / 2;
      const cy = H / 2;
      const rx = Math.max(8, W / 2 - hitArea / 2);
      const ry = rx * aspect;
      geom = { cx, cy, rx, ry, aspect };

      const fullD = arcD(cx, cy, rx, ry, ARC_START, ARC_START + ARC_SWEEP);
      trackBorder.setAttribute('d', fullD);
      track.setAttribute('d', fullD);

      if (normal && normal.length === 2) {
        const a0 = ARC_START + fracOf(normal[0]) * ARC_SWEEP;
        const a1 = ARC_START + fracOf(normal[1]) * ARC_SWEEP;
        const inset = trackW / 2 + borderW * 2 + 2;
        if (a1 - a0 > 1 && rx > inset && ry > inset) {
          range.setAttribute('d', arcD(cx, cy, rx - inset, ry - inset, a0, a1));
          range.style.display = '';
        } else {
          range.style.display = 'none';
        }
      } else {
        range.style.display = 'none';
      }

      if (currentValue !== null && fracOf(currentValue) > 0.002) {
        const endDeg = ARC_START + fracOf(currentValue) * ARC_SWEEP;
        fill.setAttribute('d', arcD(cx, cy, rx, ry, ARC_START, endDeg));
        fill.style.display = '';
      } else {
        fill.style.display = 'none';
      }

      if (currentReading !== null) {
        const mDeg = ARC_START + fracOf(currentReading) * ARC_SWEEP;
        const pad = trackW / 2 + borderW + 2;
        const pIn = ptAt(cx, cy, rx - pad, ry - pad, mDeg);
        const pOut = ptAt(cx, cy, rx + pad, ry + pad, mDeg);
        marker.setAttribute('x1', pIn.x.toFixed(2));
        marker.setAttribute('y1', pIn.y.toFixed(2));
        marker.setAttribute('x2', pOut.x.toFixed(2));
        marker.setAttribute('y2', pOut.y.toFixed(2));
        marker.style.display = '';
      } else {
        marker.style.display = 'none';
      }

      if (knob && currentValue !== null) {
        const kDeg = ARC_START + fracOf(currentValue) * ARC_SWEEP;
        const kp = ptAt(cx, cy, rx, ry, kDeg);
        knob.style.left = `${kp.x.toFixed(2)}px`;
        knob.style.top = `${kp.y.toFixed(2)}px`;
        knob.style.display = '';
      } else if (knob) {
        knob.style.display = 'none';
      }
    }

    root.setValue = (v) => {
      currentValue = typeof v === 'number' && Number.isFinite(v) ? (interactive ? clampSnap(v) : v) : null;
      renderText();
      draw();
      return root;
    };
    root.getValue = () => currentValue;
    root.setCurrent = (v) => {
      currentReading = typeof v === 'number' && Number.isFinite(v) ? v : null;
      renderText();
      draw();
      return root;
    };
    root.setMeta = (text) => {
      feedbackText = text ? text : null;
      renderText();
      return root;
    };
    root.setPending = (on) => {
      if (on) root.setAttribute('aria-busy', 'true'); else root.removeAttribute('aria-busy');
      syncButtons();
      return root;
    };
    root.setError = (msg) => {
      if (msg) {
        root.dataset.error = '';
        feedbackText = msg;
      } else {
        delete root.dataset.error;
        if (!root.hasAttribute('aria-busy') && root.getAttribute('aria-disabled') !== 'true') feedbackText = null;
      }
      renderText();
      return root;
    };
    root.setStatus = (nextStatus, nextText) => {
      currentStatus = nextStatus;
      currentStatusText = nextText;
      if (STAT_STATUS.includes(nextStatus)) {
        root.dataset.status = nextStatus;
        const dotStatus = nextStatus === 'stale' ? 'offline' : nextStatus;
        statusEl.replaceChildren(statusDot({ status: dotStatus, label: nextText || t(`status.${nextStatus}`), wrap: true }));
        statusEl.hidden = false;
      } else {
        delete root.dataset.status;
        statusEl.replaceChildren();
        statusEl.hidden = true;
      }
      return root;
    };
    root.setDisabled = (on) => {
      if (!interactive) return root;
      if (on) {
        root.setAttribute('aria-disabled', 'true');
        dialEl.setAttribute('aria-disabled', 'true');
        dialEl.removeAttribute('tabindex');
        feedbackText = t('offlineAdjust');
      } else {
        root.removeAttribute('aria-disabled');
        dialEl.removeAttribute('aria-disabled');
        dialEl.setAttribute('tabindex', '0');
        if (!('error' in root.dataset) && !root.hasAttribute('aria-busy')) feedbackText = null;
      }
      renderText();
      return root;
    };

    if (interactive) {
      let commitTimer = null;
      const scheduleCommit = (val) => {
        clearTimeout(commitTimer);
        if (onCommit) commitTimer = setTimeout(() => onCommit(val, root), 600);
      };
      const valueFromPointer = (e) => {
        const rect = dialEl.getBoundingClientRect();
        const aspect = geom ? geom.aspect : 1;
        const dx = (e.clientX - rect.left) - rect.width / 2;
        const dy = ((e.clientY - rect.top) - rect.height / 2) / aspect;
        let deg = (Math.atan2(dy, dx) * 180) / Math.PI;
        if (deg < 0) deg += 360;
        const rel = (deg - ARC_START + 360) % 360;
        const f = rel <= ARC_SWEEP ? rel / ARC_SWEEP : rel <= 315 ? 1 : 0;
        return clampSnap(min + f * (max - min));
      };
      const applyUserValue = (next, emitInput) => {
        if (next === currentValue) return;
        currentValue = next;
        if ('error' in root.dataset) delete root.dataset.error;
        feedbackText = null;
        renderText();
        draw();
        if (emitInput && onInput) onInput(currentValue, root);
      };
      const stepBy = (delta) => {
        if (isOff()) return;
        const base = currentValue ?? min;
        applyUserValue(clampSnap(base + delta), true);
        if (onChange) onChange(currentValue, root);
        scheduleCommit(currentValue);
      };

      dec.addEventListener('click', () => stepBy(-step));
      inc.addEventListener('click', () => stepBy(step));

      let dragging = false;
      dialEl.addEventListener('pointerdown', (e) => {
        if (isOff()) return;
        const rect = dialEl.getBoundingClientRect();
        const aspect = geom ? geom.aspect : 1;
        const rx = geom ? geom.rx : rect.width / 2;
        const dx = (e.clientX - rect.left) - rect.width / 2;
        const dy = ((e.clientY - rect.top) - rect.height / 2) / aspect;
        const onKnob = knob && knob.contains(e.target);
        if (!onKnob && Math.hypot(dx, dy) < rx * 0.45) return;
        dragging = true;
        dialEl.setPointerCapture(e.pointerId);
        root.dataset.state = 'pressed';
        dialEl.focus();
        applyUserValue(valueFromPointer(e), true);
      });
      dialEl.addEventListener('pointermove', (e) => {
        if (dragging) applyUserValue(valueFromPointer(e), true);
      });
      const release = () => {
        if (!dragging) return;
        dragging = false;
        delete root.dataset.state;
        if (onChange) onChange(currentValue, root);
        scheduleCommit(currentValue);
      };
      dialEl.addEventListener('pointerup', release);
      dialEl.addEventListener('pointercancel', release);
      dialEl.addEventListener('keydown', (e) => {
        if (isOff()) return;
        const base = currentValue ?? min;
        const map = {
          ArrowRight: base + step, ArrowUp: base + step,
          ArrowLeft: base - step, ArrowDown: base - step,
          PageUp: base + step * 10, PageDown: base - step * 10,
          Home: min, End: max,
        };
        if (!(e.key in map)) return;
        e.preventDefault();
        applyUserValue(clampSnap(map[e.key]), true);
        if (onChange) onChange(currentValue, root);
        scheduleCommit(currentValue);
      });
    }

    if (typeof ResizeObserver === 'function') {
      new ResizeObserver(() => draw()).observe(dialEl);
    }
    requestAnimationFrame(() => draw());
    root.setStatus(currentStatus, currentStatusText);
    if (state === 'pending') { root.setPending(true); feedbackText = t('sending'); }
    else if (state === 'error') root.setError(t('valueNoResponse'));
    else if (disabled) feedbackText = t('offlineAdjust');
    renderText();
    return root;
  }

  // ------------------------------------------------------------- Sparkline (RFC 016)
  const SVG_NS = 'http://www.w3.org/2000/svg';
  const svgEl = (tag, attrs = {}) => {
    const node = document.createElementNS(SVG_NS, tag);
    for (const [k, v] of Object.entries(attrs)) {
      if (v !== null && v !== undefined) node.setAttribute(k, String(v));
    }
    return node;
  };

  /**
   * Bare single-series trend line (no axes, no tooltips, ISA-101). Measures its host in real pixels via
   * ResizeObserver so stroke width never distorts across container widths.
   */
  function sparkline({ points = [], low, high, min, max, status = 'ok', decimals = 1, unit = '', label } = {}) {
    const band = svgEl('rect', { class: 'nn-sparkline__band' });
    const line = svgEl('path', { class: 'nn-sparkline__line' });
    const dot = svgEl('ellipse', { class: 'nn-sparkline__dot' });
    const svg = svgEl('svg', { class: 'nn-sparkline__svg', 'aria-hidden': 'true', focusable: 'false' });
    svg.append(band, line, dot);

    const root = el('span', { class: 'nn-sparkline', role: 'img' }, svg);
    let data = { points: [...points], low, high, min, max, decimals, unit, label };

    function updateA11y() {
      if (data.label) {
        root.setAttribute('aria-label', data.label);
        return;
      }
      const valid = data.points.filter((v) => typeof v === 'number' && Number.isFinite(v));
      if (!valid.length) {
        root.setAttribute('aria-label', t('trendNoData'));
        return;
      }
      const dec = data.decimals ?? 1;
      const lo = num(Math.min(...valid), dec);
      const hi = num(Math.max(...valid), dec);
      const cur = num(valid[valid.length - 1], dec);
      const now = data.unit ? `${cur} ${data.unit}` : cur;
      root.setAttribute('aria-label', t('trendSummary', { low: lo, high: hi, now }));
    }

    function draw() {
      const W = root.clientWidth;
      const H = root.clientHeight;
      if (!(W > 0 && H > 0)) return;
      svg.setAttribute('viewBox', `0 0 ${W} ${H}`);

      const cs = getComputedStyle(root);
      const dotSize = parseFloat(cs.getPropertyValue('--nn-sparkline-dot-size')) || 8;
      const ringW = parseFloat(cs.getPropertyValue('--nn-sparkline-dot-ring-width')) || 2;
      const aspect = parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--nn-display-pixel-aspect')) || 1;
      const dotRy = dotSize / 2;
      const dotRx = dotRy / aspect;
      const padX = Math.ceil(dotRx + ringW);
      const padY = Math.ceil(dotRy + ringW);
      const plotW = Math.max(1, W - padX * 2);
      const plotH = Math.max(1, H - padY * 2);

      const pts = data.points;
      const valid = pts.filter((v) => typeof v === 'number' && Number.isFinite(v));
      const hasBand = typeof data.low === 'number' && Number.isFinite(data.low) && typeof data.high === 'number' && Number.isFinite(data.high);

      const domainPts = [...valid];
      if (hasBand) domainPts.push(data.low, data.high);

      let yMin = typeof data.min === 'number' && Number.isFinite(data.min) ? data.min : (domainPts.length ? Math.min(...domainPts) : 0);
      let yMax = typeof data.max === 'number' && Number.isFinite(data.max) ? data.max : (domainPts.length ? Math.max(...domainPts) : 1);
      const rawSpan = yMax - yMin;
      if (rawSpan >= 1e-9 && !(typeof data.min === 'number' && Number.isFinite(data.min)) && !(typeof data.max === 'number' && Number.isFinite(data.max))) {
        const bandSpan = hasBand ? Math.abs(data.high - data.low) : 0;
        const extra = Math.max(rawSpan * 0.1, bandSpan * 0.3);
        yMin -= extra;
        yMax += extra;
      }

      const span = yMax - yMin;
      const yOf = (v) => {
        if (span < 1e-9) return padY + plotH / 2;
        const norm = (v - yMin) / span;
        const y = padY + (1 - norm) * plotH;
        return Math.max(padY, Math.min(H - padY, y));
      };

      if (hasBand && domainPts.length) {
        const yTop = Math.max(0, Math.min(H, yOf(Math.max(data.low, data.high))));
        const yBot = Math.max(0, Math.min(H, yOf(Math.min(data.low, data.high))));
        if (yBot - yTop > 0.5) {
          band.setAttribute('x', '0');
          band.setAttribute('y', yTop.toFixed(2));
          band.setAttribute('width', String(W));
          band.setAttribute('height', (yBot - yTop).toFixed(2));
          band.style.display = '';
        } else {
          band.style.display = 'none';
        }
      } else {
        band.style.display = 'none';
      }

      const dParts = [];
      let inRun = false;
      let runStart = null;
      let runCount = 0;
      let lastPt = null;
      const n = pts.length;
      for (let i = 0; i < n; i++) {
        const v = pts[i];
        if (typeof v === 'number' && Number.isFinite(v)) {
          const x = n <= 1 ? padX + plotW / 2 : padX + (i / (n - 1)) * plotW;
          const y = yOf(v);
          if (!inRun) {
            dParts.push(`M${x.toFixed(2)} ${y.toFixed(2)}`);
            inRun = true;
            runStart = { x, y };
            runCount = 1;
          } else {
            dParts.push(`L${x.toFixed(2)} ${y.toFixed(2)}`);
            runCount += 1;
          }
          lastPt = { x, y };
        } else {
          if (inRun && runCount === 1 && runStart) {
            dParts.push(`L${runStart.x.toFixed(2)} ${runStart.y.toFixed(2)}`);
          }
          inRun = false;
          runStart = null;
          runCount = 0;
        }
      }
      if (inRun && runCount === 1 && runStart) {
        dParts.push(`L${runStart.x.toFixed(2)} ${runStart.y.toFixed(2)}`);
      }
      line.setAttribute('d', dParts.join(' '));

      if (lastPt) {
        dot.setAttribute('cx', lastPt.x.toFixed(2));
        dot.setAttribute('cy', lastPt.y.toFixed(2));
        dot.setAttribute('rx', dotRx.toFixed(2));
        dot.setAttribute('ry', dotRy.toFixed(2));
        dot.style.display = '';
      } else {
        dot.style.display = 'none';
      }
    }

    root.setStatus = (nextStatus) => {
      if (['warning', 'critical', 'stale', 'offline'].includes(nextStatus)) root.dataset.status = nextStatus;
      else delete root.dataset.status;
      return root;
    };

    root.setData = (next = {}) => {
      data = { ...data, ...next, points: next.points ? [...next.points] : data.points };
      if ('status' in next) root.setStatus(next.status);
      updateA11y();
      draw();
      return root;
    };

    root.push = (value, maxPoints = data.points.length || 24) => {
      const next = [...data.points, value];
      while (next.length > maxPoints) next.shift();
      data.points = next;
      updateA11y();
      draw();
      return root;
    };

    if (typeof ResizeObserver === 'function') {
      new ResizeObserver(() => draw()).observe(root);
    }
    requestAnimationFrame(() => draw());
    root.setStatus(status);
    updateA11y();
    return root;
  }

  // ------------------------------------------------------------- StatTile (RFC 015)
  const STAT_STATUS = ['warning', 'critical', 'info', 'stale', 'offline'];
  /**
   * One measured, read-only value: label, formatted number + unit, optional neutral secondary line, and a StatusDot
   * row shown only when abnormal, stale or offline (ISA-101). Renders as <button> when interactive / onPress is given.
   */
  function statTile({ label, value, decimals = 0, unit = '', trend = null, secondary, status = 'ok', statusText, compact = false, interactive, aligned = false, state = 'default', onPress } = {}) {
    const isInteractive = interactive ?? Boolean(onPress);
    const classes = ['nn-stat-tile'];
    if (compact) classes.push('nn-stat-tile--compact');
    if (isInteractive) classes.push('nn-stat-tile--interactive');
    if (aligned) classes.push('nn-stat-tile--aligned');

    const box = isInteractive ? 'span' : 'div';
    const para = isInteractive ? 'span' : 'p';
    const header = el(box, { class: 'nn-stat-tile__header' },
      el(para, { class: 'nn-stat-tile__label', text: label }),
      isInteractive ? icon('chevron_right', 'nn-stat-tile__chevron') : '');
    const valueEl = el(para, { class: 'nn-stat-tile__value' });
    const trendEl = el(box, { class: 'nn-stat-tile__trend' });
    const secondaryEl = el(para, { class: 'nn-stat-tile__secondary' });
    const statusEl = el(para, { class: 'nn-stat-tile__status', 'aria-live': 'polite' });

    const root = el(isInteractive ? 'button' : 'div', {
      type: isInteractive ? 'button' : null,
      class: classes.join(' '),
      disabled: isInteractive && state === 'disabled' ? true : null,
      'data-state': isInteractive && FORCED.includes(state) ? state : null,
      tabindex: isInteractive && state !== 'default' && state !== 'disabled' ? '-1' : null,
      onclick: isInteractive && onPress ? onPress : null,
    }, header, valueEl, trendEl, secondaryEl, statusEl);

    let currentDecimals = decimals;
    let currentUnit = unit;
    let spark = null;

    root.setValue = (nextValue, opts = {}) => {
      if ('decimals' in opts) currentDecimals = opts.decimals;
      if ('unit' in opts) currentUnit = opts.unit;
      const hasNum = typeof nextValue === 'number' && Number.isFinite(nextValue);
      const formatted = hasNum ? num(nextValue, currentDecimals) : '—';
      valueEl.replaceChildren(
        el('span', { class: 'nn-stat-tile__number', text: formatted }),
        hasNum && currentUnit ? el('span', { class: 'nn-stat-tile__unit', text: currentUnit }) : '',
      );
      if ('secondary' in opts) root.setSecondary(opts.secondary);
      if ('trend' in opts) root.setTrend(opts.trend);
      return root;
    };

    root.setTrend = (nextTrend) => {
      if (nextTrend && Array.isArray(nextTrend.points)) {
        const opts = {
          ...nextTrend,
          status: root.dataset.status || 'ok',
          decimals: nextTrend.decimals ?? currentDecimals,
          unit: nextTrend.unit ?? currentUnit,
        };
        if (!spark) {
          spark = sparkline(opts);
          trendEl.replaceChildren(spark);
        } else {
          spark.setData(opts);
        }
        trendEl.hidden = false;
      } else {
        spark = null;
        trendEl.replaceChildren();
        trendEl.hidden = true;
      }
      return root;
    };

    root.setSecondary = (text) => {
      secondaryEl.textContent = text || '';
      secondaryEl.hidden = !text;
      return root;
    };

    root.setStatus = (nextStatus, nextStatusText) => {
      if (STAT_STATUS.includes(nextStatus)) {
        root.dataset.status = nextStatus;
        const dotStatus = nextStatus === 'stale' ? 'offline' : nextStatus;
        statusEl.replaceChildren(statusDot({ status: dotStatus, label: nextStatusText || t(`status.${nextStatus}`), wrap: true }));
        statusEl.hidden = false;
        if (spark) spark.setStatus(nextStatus);
      } else {
        delete root.dataset.status;
        statusEl.replaceChildren();
        statusEl.hidden = true;
        if (spark) spark.setStatus('ok');
      }
      return root;
    };

    root.setDisabled = (on) => {
      if (isInteractive) root.disabled = Boolean(on);
      return root;
    };

    root.setValue(value);
    root.setTrend(trend);
    root.setSecondary(secondary);
    root.setStatus(status, statusText);
    return root;
  }

  // ------------------------------------------------------------- Dialog (RFC 001)
  /**
   * A modal surface for a critical alarm or a confirmation. Open it with .showModal(); it closes itself when an
   * action is picked, with returnValue = the action's value. actions: [{ label, variant, value, dismiss, onClick }],
   * the dismissive one first; `dismiss` marks the one Esc picks and gets the focus. Without one (an alarm), Esc
   * does nothing (closedby="none") and the focus goes to the first action. A tap on the scrim never closes it.
   */
  let dialogCount = 0;
  function dialog({ status, icon: glyph, title, body, meta, actions = [] } = {}) {
    const id = `nn-dialog-${++dialogCount}`;
    const dismissal = actions.find((a) => a.dismiss);
    const root = el('dialog', {
      class: 'nn-dialog',
      role: status === 'warning' || status === 'critical' ? 'alertdialog' : null,
      'data-status': status || null,
      // An alarm closes only through its action: no close request (Esc), even repeated, which a cancel handler cannot
      // stop (the browser lets a second Esc through). Confirmations take Esc as their dismissive action.
      closedby: dismissal ? 'closerequest' : 'none',
      'aria-labelledby': `${id}-title`,
      'aria-describedby': body ? `${id}-body` : null,
    });
    const buttons = actions.map((a) => {
      const b = button({
        variant: a.variant ?? 'secondary',
        label: a.label,
        onClick: (e) => {
          if (a.onClick) a.onClick(e);
          root.close(a.value ?? a.label);
        },
      });
      // showModal() focuses the first action, the dismissive one by the order rule; autofocus only when it is not
      // first (an autofocus attribute would also take the page's focus wherever the dialog is shown in place).
      if (a === dismissal && a !== actions[0]) b.autofocus = true;
      return b;
    });
    root.append(
      el('div', { class: 'nn-dialog__header' },
        glyph ? icon(glyph, 'nn-dialog__icon') : '',
        el('h2', { class: 'nn-dialog__title', id: `${id}-title`, text: title })),
      body ? el('p', { class: 'nn-dialog__body', id: `${id}-body`, text: body }) : '',
      meta ? el('p', { class: 'nn-dialog__meta', text: meta }) : '',
      el('div', { class: 'nn-dialog__actions' }, ...buttons));
    // Esc: the dismissive action, closed here so returnValue is its value (the browser's own close empties it); an
    // alarm has none and stays open where closedby is not supported.
    root.addEventListener('cancel', (e) => {
      e.preventDefault();
      if (dismissal) root.close(dismissal.value ?? dismissal.label);
    });
    return root;
  }

  // ------------------------------------------------------------- Sheet (RFC 018)
  /**
   * Non-critical modal panel sliding from the bottom (default) or trailing edge (--end). Not for alarms (Dialog).
   * Options: { title, placement: 'bottom'|'end', content, actions, dismissible = true, onClose }.
   * Methods: present(opener?), dismiss(reason?), setTitle(text), setContent(content). Native <dialog> open/close/show untouched.
   * onClose(reason) receives 'close' | 'scrim' | 'escape' | 'action'.
   */
  let sheetCount = 0;
  function sheet({ title = '', placement = 'bottom', content, actions = [], dismissible = true, onClose } = {}) {
    const id = `nn-sheet-${++sheetCount}`;
    const isEnd = placement === 'end';
    const root = el('dialog', {
      class: `nn-sheet${isEnd ? ' nn-sheet--end' : ''}`,
      closedby: dismissible ? 'closerequest' : 'none',
      'aria-labelledby': `${id}-title`,
    });

    const titleEl = el('h2', { class: 'nn-sheet__title', id: `${id}-title`, text: title });
    const closeBtn = button({
      variant: 'ghost',
      size: 'sm',
      icon: 'close',
      ariaLabel: t('close'),
      onClick: () => dismiss('close'),
    });
    closeBtn.classList.add('nn-sheet__close');
    const headerEl = el('div', { class: 'nn-sheet__header' }, titleEl, closeBtn);
    const bodyEl = el('div', { class: 'nn-sheet__body' });
    const footerEl = el('div', { class: 'nn-sheet__footer' });

    const normalizeContent = (next) => {
      if (next === undefined || next === null) return [];
      const arr = Array.isArray(next) ? next : [next];
      return arr.filter((item) => item !== undefined && item !== null && item !== false)
        .map((item) => (item instanceof Node ? item : document.createTextNode(String(item))));
    };

    const actionButtons = actions.map((a) => button({
      variant: a.variant ?? 'secondary',
      size: a.size ?? 'md',
      icon: a.icon,
      disabled: a.disabled,
      label: a.label,
      onClick: (e) => {
        if (a.onClick) a.onClick(e, root);
        dismiss(a.reason ?? 'action');
      },
    }));
    if (actionButtons.length) {
      footerEl.replaceChildren(...actionButtons);
      footerEl.hidden = false;
    } else {
      footerEl.hidden = true;
    }

    root.append(headerEl, bodyEl, footerEl);

    const FOCUSABLE = 'button:not(:disabled), [href], input:not(:disabled), select:not(:disabled), textarea:not(:disabled), [tabindex]:not([tabindex="-1"])';
    const parseCssMs = (raw) => {
      const first = String(raw || '').split(',')[0].trim();
      const val = parseFloat(first);
      if (!Number.isFinite(val) || val <= 0) return 0;
      return first.endsWith('ms') ? val : first.endsWith('s') ? val * 1000 : 0;
    };

    let openerEl = null;
    let closing = false;
    let notified = false;
    let pendingReason = null;
    let closeTimer = null;
    let animDone = null;

    function clearAnim() {
      clearTimeout(closeTimer);
      closeTimer = null;
      if (animDone) {
        root.removeEventListener('animationend', animDone);
        root.removeEventListener('animationcancel', animDone);
        animDone = null;
      }
    }

    function finishClose(reason) {
      clearAnim();
      delete root.dataset.closing;
      closing = false;
      pendingReason = reason;
      if (root.open) root.close(reason);
    }

    function dismiss(reason = 'close') {
      if (!root.open || closing) return root;
      const reduced = typeof window.matchMedia === 'function' && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
      const cs = getComputedStyle(root);
      if (reduced || !root.isConnected || cs.display === 'none') {
        finishClose(reason);
        return root;
      }
      closing = true;
      pendingReason = reason;
      root.dataset.closing = '';
      const anim = getComputedStyle(root);
      const durMs = parseCssMs(anim.animationDuration) || parseCssMs(anim.getPropertyValue('--nn-motion-duration-exit'));
      if (anim.animationName === 'none' || durMs <= 0) {
        finishClose(reason);
        return root;
      }
      animDone = (e) => {
        if (e.target !== root) return;
        finishClose(reason);
      };
      root.addEventListener('animationend', animDone);
      root.addEventListener('animationcancel', animDone);
      closeTimer = setTimeout(() => finishClose(reason), Math.ceil(durMs * 1.5));
      return root;
    }

    root.addEventListener('close', () => {
      clearAnim();
      delete root.dataset.closing;
      closing = false;
      if (notified) return;
      notified = true;
      const reason = pendingReason || root.returnValue || 'close';
      pendingReason = null;
      if (openerEl && openerEl.isConnected && typeof openerEl.focus === 'function') {
        openerEl.focus({ preventScroll: true });
      }
      if (onClose) onClose(reason, root);
    });

    root.setTitle = (next) => {
      titleEl.textContent = next ?? '';
      return root;
    };
    root.setContent = (next) => {
      bodyEl.replaceChildren(...normalizeContent(next));
      return root;
    };
    root.present = (opener) => {
      if (root.open && !closing) return root;
      clearAnim();
      delete root.dataset.closing;
      closing = false;
      notified = false;
      pendingReason = null;
      root.returnValue = '';
      openerEl = opener instanceof HTMLElement ? opener : (document.activeElement instanceof HTMLElement ? document.activeElement : null);
      if (!root.isConnected) document.body.append(root);
      root.showModal();
      const target = bodyEl.querySelector(FOCUSABLE) || footerEl.querySelector(FOCUSABLE) || closeBtn;
      if (target && typeof target.focus === 'function') target.focus({ preventScroll: true });
      return root;
    };
    root.dismiss = dismiss;

    root.addEventListener('cancel', (e) => {
      e.preventDefault();
      if (dismissible) dismiss('escape');
    });
    root.addEventListener('click', (e) => {
      if (!dismissible || e.target !== root || e.detail === 0) return;
      const r = root.getBoundingClientRect();
      const inside = e.clientX >= r.left && e.clientX <= r.right && e.clientY >= r.top && e.clientY <= r.bottom;
      if (!inside) dismiss('scrim');
    });

    root.setContent(content);
    return root;
  }

  // ------------------------------------------------------------- Picker (RFC 019)
  let pickerSeq = 0;
  /**
   * Closed single-choice field (Input look) opening an NN.sheet of NN.listItem radio options.
   * options: [{ value, label, subtitle, icon, disabled, reason }].
   * Methods: setValue(v), setPending(v|null), setError(msg|null), setDisabled(on), createSheet(opts?), openSheet(), value (getter).
   */
  function picker({ label, options = [], value, placeholder, placement, helper, error, state = 'default', disabled = false, onChange, onSheetClose } = {}) {
    const id = `nn-picker-${++pickerSeq}`;
    const valueEl = el('span', { class: 'nn-picker__value' });
    const iconEl = el('span', { class: 'nn-picker__icon material-symbols-rounded', 'aria-hidden': 'true' });
    iconEl.hidden = true;
    const chevronEl = icon('expand_more', 'nn-picker__chevron');
    const fieldEl = el('button', {
      type: 'button',
      class: 'nn-picker__field',
      id,
      'aria-haspopup': 'dialog',
      'aria-expanded': 'false',
      'aria-describedby': `${id}-message`,
    }, iconEl, valueEl, chevronEl);
    const messageEl = el('p', { class: 'nn-picker__message', id: `${id}-message`, 'aria-live': 'polite' });
    const root = el('div', {
      class: 'nn-picker',
      'data-state': FORCED.includes(state) ? state : null,
    }, label ? el('label', { class: 'nn-picker__label', for: id, text: label }) : '', fieldEl, messageEl);

    let reported = value;
    let pending = null;
    let errorText = '';
    let offlineText = '';
    let activeSheet = null;
    let closeReason = null;

    const currentOpt = () => {
      const shown = pending !== null && pending !== undefined ? pending : reported;
      return options.find((o) => o.value === shown) || null;
    };

    function syncField() {
      const opt = currentOpt();
      const shownText = opt ? opt.label : (placeholder || t('selectPlaceholder'));
      if (opt && opt.icon) {
        iconEl.textContent = opt.icon;
        iconEl.hidden = false;
      } else {
        iconEl.textContent = '';
        iconEl.hidden = true;
      }
      valueEl.textContent = shownText;
      if (opt) valueEl.removeAttribute('data-placeholder');
      else valueEl.setAttribute('data-placeholder', '');
      fieldEl.setAttribute('aria-label', label ? `${label}: ${shownText}` : shownText);

      const err = root.dataset.status === 'error';
      const busy = root.hasAttribute('aria-busy');
      const msg = busy ? t('sending') : err ? errorText : (offlineText || helper || '');
      messageEl.replaceChildren(err && !busy ? icon('error', 'nn-picker__message-icon') : '', msg);
      messageEl.hidden = !msg;
    }

    function createSheet({ staticOpen = false } = {}) {
      const shown = pending !== null && pending !== undefined ? pending : reported;
      let selectedRow = null;
      const rows = [];
      let sheetRef = null;

      for (const o of options) {
        const isChecked = o.value === shown;
        const row = listItem({
          icon: o.icon,
          title: o.label,
          subtitle: o.disabled && o.reason ? o.reason : o.subtitle,
          trailing: isChecked ? icon('check', 'nn-picker__check') : null,
          interactive: true,
          chevron: false,
          disabled: Boolean(o.disabled),
          onClick: () => {
            if (o.disabled || staticOpen) return;
            closeReason = 'action';
            if (sheetRef) sheetRef.dismiss('action');
            if (onChange) onChange(o.value, root);
            else root.setValue(o.value);
          },
        });
        row.setAttribute('role', 'radio');
        row.setAttribute('aria-checked', String(isChecked));
        row.tabIndex = -1;
        if (isChecked) selectedRow = row;
        rows.push({ opt: o, row });
      }

      const enabled = rows.filter((r) => !r.opt.disabled);
      const focusTarget = (selectedRow && enabled.some((r) => r.row === selectedRow)) ? selectedRow : enabled[0]?.row;
      if (focusTarget) focusTarget.tabIndex = 0;

      enabled.forEach(({ row }, idx) => {
        row.addEventListener('keydown', (e) => {
          const step = { ArrowDown: 1, ArrowRight: 1, ArrowUp: -1, ArrowLeft: -1 }[e.key];
          let targetIdx = null;
          if (step !== undefined) targetIdx = (idx + step + enabled.length) % enabled.length;
          else if (e.key === 'Home') targetIdx = 0;
          else if (e.key === 'End') targetIdx = enabled.length - 1;
          if (targetIdx === null) return;
          e.preventDefault();
          enabled.forEach((entry, i) => { entry.row.tabIndex = i === targetIdx ? 0 : -1; });
          enabled[targetIdx].row.focus();
        });
      });

      const listNode = list({ items: rows.map((r) => r.row) });
      const itemsBox = listNode.querySelector('.nn-list__items');
      if (itemsBox) {
        itemsBox.setAttribute('role', 'radiogroup');
        if (label) itemsBox.setAttribute('aria-label', label);
      }

      const resolvedPlacement = placement || (document.documentElement.dataset.platform === 'embedded-7in' ? 'end' : 'bottom');
      sheetRef = sheet({
        title: label,
        placement: resolvedPlacement,
        content: listNode,
        onClose: (reason) => {
          const finalReason = closeReason || reason;
          closeReason = null;
          fieldEl.setAttribute('aria-expanded', 'false');
          if (activeSheet === sheetRef) activeSheet = null;
          if (!staticOpen && sheetRef.isConnected) sheetRef.remove();
          if (onSheetClose) onSheetClose(finalReason, root);
        },
      });
      sheetRef.selectedRow = selectedRow;
      sheetRef.scrollSelected = () => {
        if (selectedRow && typeof selectedRow.scrollIntoView === 'function') {
          selectedRow.scrollIntoView({ block: 'nearest' });
        }
      };
      return sheetRef;
    }

    function openSheet() {
      if (fieldEl.disabled || root.getAttribute('aria-disabled') === 'true' || root.hasAttribute('aria-busy')) return null;
      closeReason = null;
      const s = createSheet({ staticOpen: false });
      activeSheet = s;
      fieldEl.setAttribute('aria-expanded', 'true');
      s.present(fieldEl);
      const focusTarget = (s.selectedRow && s.selectedRow.getAttribute('aria-disabled') !== 'true')
        ? s.selectedRow
        : s.querySelector('[role="radio"]:not([aria-disabled="true"])');
      if (focusTarget) focusTarget.focus({ preventScroll: true });
      s.scrollSelected();
      requestAnimationFrame(() => s.scrollSelected());
      return s;
    }

    fieldEl.addEventListener('click', openSheet);

    root.setValue = (v) => {
      reported = v;
      pending = null;
      root.removeAttribute('aria-busy');
      syncField();
      return root;
    };
    root.setPending = (v) => {
      if (v === null || v === undefined || v === false) {
        pending = null;
        root.removeAttribute('aria-busy');
      } else {
        pending = v;
        root.setAttribute('aria-busy', 'true');
      }
      syncField();
      return root;
    };
    root.setError = (msg) => {
      errorText = msg || '';
      if (msg) root.dataset.status = 'error';
      else delete root.dataset.status;
      syncField();
      return root;
    };
    root.setDisabled = (on, msg) => {
      const off = Boolean(on);
      fieldEl.disabled = off;
      if (off) {
        root.setAttribute('aria-disabled', 'true');
        offlineText = msg === undefined ? t('offlineAdjust') : (msg || '');
      } else {
        root.removeAttribute('aria-disabled');
        offlineText = '';
      }
      syncField();
      return root;
    };
    root.createSheet = createSheet;
    root.openSheet = openSheet;
    Object.defineProperty(root, 'value', { get: () => reported });

    if (disabled || state === 'disabled') root.setDisabled(true);
    else if (state === 'pending') root.setPending(value ?? options[0]?.value);
    else if (error || state === 'error') root.setError(error || t('stateNoResponse'));
    else syncField();

    return root;
  }

  // ------------------------------------------------------------- Calendar (RFC 020)
  // Dates are ISO 'YYYY-MM-DD' strings in and out: a calendar day, not an instant, so no time zone can shift it.
  // Arithmetic runs on UTC midnights; ISO strings compare in date order as plain strings.
  const DAY_MS = 86400000;
  const isoToUtc = (iso) => { const [y, m, d] = iso.split('-').map(Number); return Date.UTC(y, m - 1, d); };
  const utcToIso = (ms) => new Date(ms).toISOString().slice(0, 10);
  const addDays = (iso, n) => utcToIso(isoToUtc(iso) + n * DAY_MS);
  const isoDow = (iso) => ((new Date(isoToUtc(iso)).getUTCDay() + 6) % 7) + 1; // 1 = Monday ... 7 = Sunday
  function addMonths(iso, n) {
    const d = new Date(isoToUtc(iso));
    const y = d.getUTCFullYear();
    const m = d.getUTCMonth() + n;
    const last = new Date(Date.UTC(y, m + 1, 0)).getUTCDate();
    return utcToIso(Date.UTC(y, m, Math.min(d.getUTCDate(), last)));
  }
  const monthOf = (iso) => `${iso.slice(0, 7)}-01`;
  const todayIso = () => { const n = new Date(); return utcToIso(Date.UTC(n.getFullYear(), n.getMonth(), n.getDate())); };
  /** First day of the week for a locale (1 = Monday ... 7 = Sunday) from Intl week info; Monday when unknown. */
  function weekStart(loc) {
    try {
      const l = new Intl.Locale(loc);
      const info = typeof l.getWeekInfo === 'function' ? l.getWeekInfo() : l.weekInfo;
      if (info && info.firstDay) return info.firstDay;
    } catch (err) { /* an old engine without Intl.Locale: fall through to Monday */ }
    return 1;
  }
  const fmtDate = (iso, opts) => new Intl.DateTimeFormat(locale(), { ...opts, timeZone: 'UTC' }).format(isoToUtc(iso));
  const capitalize = (s) => s.charAt(0).toLocaleUpperCase(locale()) + s.slice(1);

  /**
   * A month grid (RFC 020). mode: 'single' (value: ISO date or null) | 'range' (value: { start, end }, end null while
   * the second tap is pending). min / max: ISO bounds; disabledDates / marked: ISO lists. month: 'YYYY-MM' shown first.
   * firstDay: 1 (Monday) ... 7 (Sunday), default from the locale. layout: 'stacked' | 'side'. aside: a node shown under
   * the title in the side layout (a summary, an action). today: pins "today" (specimens). forced: { iso: 'hover' |
   * 'pressed' | 'focused' } forces a day's state (specimens). onChange(value, el) after every tap.
   * Methods: value (getter), setValue(v), setMonth('YYYY-MM'), setMarked(list), focusDay(iso).
   */
  let calendarSeq = 0;
  function calendar({ mode = 'single', value = null, month, min, max, disabledDates = [], marked = [], firstDay,
    layout = 'stacked', aside, today = todayIso(), forced = {}, label, onChange } = {}) {
    const id = `nn-calendar-${++calendarSeq}`;
    let current = mode === 'range' ? { start: value?.start ?? null, end: value?.end ?? null } : (value ?? null);
    const anchor = () => (mode === 'range' ? current.start : current);
    let view = monthOf(month ? `${month}-01` : anchor() || today);
    let focusIso = null;
    let markSet = new Set(marked);
    const disabledSet = new Set(disabledDates);
    const start = () => firstDay || weekStart(locale());

    const title = el('h3', { class: 'nn-calendar__title', id: `${id}-title`, 'aria-live': 'polite' });
    const navBtn = (dir) => button({
      variant: 'ghost', size: 'sm', icon: dir < 0 ? 'chevron_left' : 'chevron_right',
      ariaLabel: t(dir < 0 ? 'calendar.prev' : 'calendar.next'),
      onClick: () => { view = addMonths(view, dir); focusIso = null; render(); },
    });
    const prev = navBtn(-1);
    const next = navBtn(1);
    const grid = el('div', { class: 'nn-calendar__grid', role: 'grid', 'aria-labelledby': `${id}-title` });
    if (label) grid.setAttribute('aria-label', label);
    const root = el('div', { class: `nn-calendar${layout === 'side' ? ' nn-calendar--side' : ''}`, id },
      el('div', { class: 'nn-calendar__header' }, title, el('div', { class: 'nn-calendar__nav' }, prev, next)),
      aside ? el('div', { class: 'nn-calendar__aside' }, aside) : '',
      grid);

    const isDisabled = (iso) => (min && iso < min) || (max && iso > max) || disabledSet.has(iso);
    const clamp = (iso) => (min && iso < min ? min : max && iso > max ? max : iso);
    const gridStart = () => addDays(view, -((isoDow(view) - start() + 7) % 7));
    const inView = (iso) => monthOf(iso) === view;

    function rangeOf(iso) {
      if (mode !== 'range' || !current.start || !current.end || current.start === current.end) return null;
      if (iso === current.start) return 'start';
      if (iso === current.end) return 'end';
      return iso > current.start && iso < current.end ? 'middle' : null;
    }
    function isSelected(iso) {
      if (mode !== 'range') return iso === current;
      if (!current.start) return false;
      if (!current.end) return iso === current.start;
      return iso >= current.start && iso <= current.end;
    }
    function rovingDay() {
      // keyboard focus may rest on a disabled day (APG: it stays focusable, aria-disabled); a fresh entry prefers one that works
      if (focusIso && inView(focusIso)) return focusIso;
      const candidates = [anchor(), today].filter((d) => d && inView(d) && !isDisabled(d));
      if (candidates.length) return candidates[0];
      for (let d = view; inView(d); d = addDays(d, 1)) if (!isDisabled(d)) return d;
      return view;
    }

    function render() {
      const keepFocus = grid.contains(document.activeElement);
      title.textContent = capitalize(fmtDate(view, { month: 'long', year: 'numeric' }));
      prev.disabled = Boolean(min && addDays(view, -1) < min);
      next.disabled = Boolean(max && addMonths(view, 1) > max);
      const first = gridStart();
      const roving = rovingDay();
      const head = el('div', { class: 'nn-calendar__row', role: 'row' });
      for (let i = 0; i < 7; i++) {
        const d = addDays(first, i);
        head.append(el('span', { class: 'nn-calendar__weekday', role: 'columnheader', 'aria-label': fmtDate(d, { weekday: 'long' }), text: fmtDate(d, { weekday: 'short' }) }));
      }
      const rows = [head];
      for (let w = 0; w < 6; w++) {
        const row = el('div', { class: 'nn-calendar__row', role: 'row' });
        for (let i = 0; i < 7; i++) {
          const iso = addDays(first, w * 7 + i);
          const markedDay = markSet.has(iso);
          const day = el('button', {
            type: 'button',
            class: 'nn-calendar__day',
            role: 'gridcell',
            tabindex: iso === roving ? '0' : '-1',
            'aria-disabled': isDisabled(iso) ? 'true' : null,
            'aria-selected': String(isSelected(iso)),
            'aria-current': iso === today ? 'date' : null,
            'aria-label': fmtDate(iso, { dateStyle: 'full' }) + (markedDay ? `, ${t('calendar.marked')}` : ''),
            'data-date': iso,
            'data-outside': inView(iso) ? null : '',
            'data-range': rangeOf(iso),
            'data-state': FORCED.includes(forced[iso]) ? forced[iso] : null,
          }, el('span', { class: 'nn-calendar__disc' }, document.createTextNode(num(Number(iso.slice(8)), 0)),
            markedDay ? el('span', { class: 'nn-calendar__mark', 'aria-hidden': 'true' }) : ''));
          row.append(day);
        }
        rows.push(row);
      }
      grid.replaceChildren(...rows);
      if (keepFocus) grid.querySelector(`[data-date="${roving}"]`)?.focus();
    }

    function select(iso) {
      if (isDisabled(iso)) return;
      if (mode !== 'range') current = iso;
      else if (!current.start || current.end) current = { start: iso, end: null };
      else current = iso < current.start ? { start: iso, end: current.start } : { start: current.start, end: iso };
      focusIso = iso;
      view = monthOf(iso);
      render();
      if (onChange) onChange(root.value, root);
    }

    grid.addEventListener('click', (e) => {
      const day = e.target.closest('.nn-calendar__day');
      if (day) select(day.dataset.date);
    });
    grid.addEventListener('keydown', (e) => {
      const day = e.target.closest('.nn-calendar__day');
      if (!day) return;
      const from = day.dataset.date;
      const back = (isoDow(from) - start() + 7) % 7;
      const moves = {
        ArrowLeft: () => addDays(from, -1),
        ArrowRight: () => addDays(from, 1),
        ArrowUp: () => addDays(from, -7),
        ArrowDown: () => addDays(from, 7),
        Home: () => addDays(from, -back),
        End: () => addDays(from, 6 - back),
        PageUp: () => addMonths(from, e.shiftKey ? -12 : -1),
        PageDown: () => addMonths(from, e.shiftKey ? 12 : 1),
      };
      if (!moves[e.key]) return;
      e.preventDefault();
      root.focusDay(clamp(moves[e.key]()));
    });

    Object.defineProperty(root, 'value', {
      get: () => (mode === 'range' ? { ...current } : current),
    });
    root.setValue = (v) => {
      current = mode === 'range' ? { start: v?.start ?? null, end: v?.end ?? null } : (v ?? null);
      if (anchor()) view = monthOf(anchor());
      render();
      return root;
    };
    root.setMonth = (ym) => { view = `${ym}-01`; focusIso = null; render(); return root; };
    root.setMarked = (list) => { markSet = new Set(list); render(); return root; };
    root.focusDay = (iso) => {
      focusIso = iso;
      view = monthOf(iso);
      render();
      grid.querySelector(`[data-date="${iso}"]`)?.focus();
      return root;
    };
    render();
    return root;
  }

  // ------------------------------------------------------------- QR code encoder (RFC 021)
  // QR Code Model 2 (ISO/IEC 18004), byte mode (UTF-8), versions 1-40, error correction L / M / Q / H, the mask with
  // the lowest penalty. Written from the standard; checked module for module against Project Nayuki's qrcodegen as
  // LVGL 9 ships it (the encoder inside lv_qrcode) by tools/sim/qr-check.mjs, so the panel and the web draw the same code.
  const QR_ECC = { L: 0, M: 1, Q: 2, H: 3 };
  const QR_FORMAT_BITS = [1, 0, 3, 2]; // L, M, Q, H as written in the format information
  const QR_ECC_PER_BLOCK = [
    [-1, 7, 10, 15, 20, 26, 18, 20, 24, 30, 18, 20, 24, 26, 30, 22, 24, 28, 30, 28, 28, 28, 28, 30, 30, 26, 28, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30],
    [-1, 10, 16, 26, 18, 24, 16, 18, 22, 22, 26, 30, 22, 22, 24, 24, 28, 28, 26, 26, 26, 26, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 28],
    [-1, 13, 22, 18, 26, 18, 24, 18, 22, 20, 24, 28, 26, 24, 20, 30, 24, 28, 28, 26, 30, 28, 30, 30, 30, 30, 28, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30],
    [-1, 17, 28, 22, 16, 22, 28, 26, 26, 24, 28, 24, 28, 22, 24, 24, 30, 28, 28, 26, 28, 30, 24, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30],
  ];
  const QR_BLOCKS = [
    [-1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 4, 6, 6, 6, 6, 7, 8, 8, 9, 9, 10, 12, 12, 12, 13, 14, 15, 16, 17, 18, 19, 19, 20, 21, 22, 24, 25],
    [-1, 1, 1, 1, 2, 2, 4, 4, 4, 5, 5, 5, 8, 9, 9, 10, 10, 11, 13, 14, 16, 17, 17, 18, 20, 21, 23, 25, 26, 28, 29, 31, 33, 35, 37, 38, 40, 43, 45, 47, 49],
    [-1, 1, 1, 2, 2, 4, 4, 6, 6, 8, 8, 8, 10, 12, 16, 12, 17, 16, 18, 21, 20, 23, 23, 25, 27, 29, 34, 34, 35, 38, 40, 43, 45, 48, 51, 53, 56, 59, 62, 65, 68],
    [-1, 1, 1, 2, 4, 4, 4, 5, 6, 8, 8, 11, 11, 16, 16, 18, 16, 19, 21, 25, 25, 25, 34, 30, 32, 35, 37, 40, 42, 45, 48, 51, 54, 57, 60, 63, 66, 70, 74, 77, 81],
  ];
  const qrRawModules = (ver) => {
    let n = (16 * ver + 128) * ver + 64;
    if (ver >= 2) {
      const align = Math.floor(ver / 7) + 2;
      n -= (25 * align - 10) * align - 55;
      if (ver >= 7) n -= 36;
    }
    return n;
  };
  const qrDataCodewords = (ver, e) => Math.floor(qrRawModules(ver) / 8) - QR_ECC_PER_BLOCK[e][ver] * QR_BLOCKS[e][ver];
  function gfMul(x, y) { // GF(2^8) modulo x^8 + x^4 + x^3 + x^2 + 1
    let z = 0;
    for (let i = 7; i >= 0; i--) {
      z = (z << 1) ^ ((z >>> 7) * 0x11d);
      z ^= ((y >>> i) & 1) * x;
    }
    return z & 0xff;
  }
  function rsDivisor(degree) {
    const r = new Array(degree).fill(0);
    r[degree - 1] = 1;
    let root = 1;
    for (let i = 0; i < degree; i++) {
      for (let j = 0; j < degree; j++) {
        r[j] = gfMul(r[j], root);
        if (j + 1 < degree) r[j] ^= r[j + 1];
      }
      root = gfMul(root, 0x02);
    }
    return r;
  }
  function rsRemainder(data, divisor) {
    const r = new Array(divisor.length).fill(0);
    for (const b of data) {
      const factor = b ^ r.shift();
      r.push(0);
      divisor.forEach((c, i) => { r[i] ^= gfMul(c, factor); });
    }
    return r;
  }

  /** Encodes text (UTF-8, byte mode) and returns { size, version, ecc, mask, dark(x, y) }, or null when it does not fit. */
  function qrEncode(text, ecc = 'M') {
    const bytes = Array.from(new TextEncoder().encode(text));
    let e = QR_ECC[ecc] ?? QR_ECC.M;
    let ver = 1;
    const usedBits = (v) => 4 + (v <= 9 ? 8 : 16) + bytes.length * 8;
    for (; ver <= 40 && usedBits(ver) > qrDataCodewords(ver, e) * 8; ver++);
    if (ver > 40) return null;
    for (let higher = e + 1; higher <= QR_ECC.H; higher++) if (usedBits(ver) <= qrDataCodewords(ver, higher) * 8) e = higher;

    // data codewords: mode 0100, character count, bytes, terminator, byte padding, pad codewords
    const bits = [];
    const put = (val, len) => { for (let i = len - 1; i >= 0; i--) bits.push((val >>> i) & 1); };
    put(4, 4);
    put(bytes.length, ver <= 9 ? 8 : 16);
    bytes.forEach((b) => put(b, 8));
    const capacity = qrDataCodewords(ver, e) * 8;
    put(0, Math.min(4, capacity - bits.length));
    put(0, (8 - (bits.length % 8)) % 8);
    for (let pad = 0xec; bits.length < capacity; pad ^= 0xec ^ 0x11) put(pad, 8);
    const data = [];
    for (let i = 0; i < bits.length; i += 8) data.push(bits.slice(i, i + 8).reduce((acc, b) => (acc << 1) | b, 0));

    // error correction per block, then interleave
    const numBlocks = QR_BLOCKS[e][ver];
    const eccLen = QR_ECC_PER_BLOCK[e][ver];
    const raw = Math.floor(qrRawModules(ver) / 8);
    const numShort = numBlocks - (raw % numBlocks);
    const shortLen = Math.floor(raw / numBlocks);
    const divisor = rsDivisor(eccLen);
    const blocks = [];
    for (let i = 0, k = 0; i < numBlocks; i++) {
      const dat = data.slice(k, k + shortLen - eccLen + (i < numShort ? 0 : 1));
      k += dat.length;
      const block = dat.concat(rsRemainder(dat, divisor));
      if (i < numShort) block.splice(dat.length, 0, 0); // a placeholder, skipped below
      blocks.push(block);
    }
    const codewords = [];
    for (let i = 0; i < blocks[0].length; i++) {
      blocks.forEach((block, j) => { if (i !== shortLen - eccLen || j >= numShort) codewords.push(block[i]); });
    }

    // the matrix: function patterns first, then the codewords in the zigzag
    const size = ver * 4 + 17;
    const mod = Array.from({ length: size }, () => new Array(size).fill(false));
    const fn = Array.from({ length: size }, () => new Array(size).fill(false));
    const set = (x, y, dark) => { mod[y][x] = dark; fn[y][x] = true; };
    for (let i = 0; i < size; i++) { set(6, i, i % 2 === 0); set(i, 6, i % 2 === 0); }
    const finder = (cx, cy) => {
      for (let dy = -4; dy <= 4; dy++) {
        for (let dx = -4; dx <= 4; dx++) {
          const d = Math.max(Math.abs(dx), Math.abs(dy));
          const x = cx + dx;
          const y = cy + dy;
          if (x >= 0 && x < size && y >= 0 && y < size) set(x, y, d !== 2 && d !== 4);
        }
      }
    };
    finder(3, 3);
    finder(size - 4, 3);
    finder(3, size - 4);
    const align = [];
    if (ver > 1) {
      const n = Math.floor(ver / 7) + 2;
      const step = ver === 32 ? 26 : Math.floor((ver * 4 + n * 2 + 1) / (n * 2 - 2)) * 2;
      for (let i = n - 1, pos = ver * 4 + 10; i >= 1; i--, pos -= step) align[i] = pos;
      align[0] = 6;
    }
    align.forEach((ay, i) => align.forEach((ax, j) => {
      if ((i === 0 && j === 0) || (i === 0 && j === align.length - 1) || (i === align.length - 1 && j === 0)) return;
      for (let dy = -2; dy <= 2; dy++) for (let dx = -2; dx <= 2; dx++) set(ax + dx, ay + dy, Math.max(Math.abs(dx), Math.abs(dy)) !== 1);
    }));
    const formatBits = (mask) => {
      const d = (QR_FORMAT_BITS[e] << 3) | mask;
      let rem = d;
      for (let i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >>> 9) * 0x537);
      const b = ((d << 10) | rem) ^ 0x5412;
      const bit = (i) => ((b >>> i) & 1) === 1;
      for (let i = 0; i <= 5; i++) set(8, i, bit(i));
      set(8, 7, bit(6));
      set(8, 8, bit(7));
      set(7, 8, bit(8));
      for (let i = 9; i < 15; i++) set(14 - i, 8, bit(i));
      for (let i = 0; i < 8; i++) set(size - 1 - i, 8, bit(i));
      for (let i = 8; i < 15; i++) set(8, size - 15 + i, bit(i));
      set(8, size - 8, true);
    };
    formatBits(0); // reserve the area; the real bits are written once the mask is chosen
    if (ver >= 7) {
      let rem = ver;
      for (let i = 0; i < 12; i++) rem = (rem << 1) ^ ((rem >>> 11) * 0x1f25);
      const b = (ver << 12) | rem;
      for (let i = 0; i < 18; i++) {
        const dark = ((b >>> i) & 1) === 1;
        const a = size - 11 + (i % 3);
        const c = Math.floor(i / 3);
        set(a, c, dark);
        set(c, a, dark);
      }
    }
    let n = 0;
    for (let right = size - 1; right >= 1; right -= 2) {
      if (right === 6) right = 5;
      for (let v = 0; v < size; v++) {
        for (let j = 0; j < 2; j++) {
          const x = right - j;
          const y = ((right + 1) & 2) === 0 ? size - 1 - v : v;
          if (!fn[y][x] && n < codewords.length * 8) {
            mod[y][x] = ((codewords[n >>> 3] >>> (7 - (n & 7))) & 1) === 1;
            n++;
          }
        }
      }
    }

    const MASKS = [
      (x, y) => (x + y) % 2 === 0, (x, y) => y % 2 === 0, (x) => x % 3 === 0, (x, y) => (x + y) % 3 === 0,
      (x, y) => (Math.floor(x / 3) + Math.floor(y / 2)) % 2 === 0, (x, y) => ((x * y) % 2) + ((x * y) % 3) === 0,
      (x, y) => (((x * y) % 2) + ((x * y) % 3)) % 2 === 0, (x, y) => (((x + y) % 2) + ((x * y) % 3)) % 2 === 0,
    ];
    const applyMask = (m) => {
      for (let y = 0; y < size; y++) for (let x = 0; x < size; x++) if (!fn[y][x] && MASKS[m](x, y)) mod[y][x] = !mod[y][x];
    };
    const penalty = () => {
      let score = 0;
      // The finder-like rule as in the qrcodegen that LVGL 9 ships (lv_qrcode), so both pick the same mask.
      const addHistory = (run, h) => { h.pop(); h.unshift(run); };
      const finderLike = (h) => {
        const k = h[1];
        return k > 0 && h[2] === k && h[4] === k && h[5] === k && h[3] === k * 3 && (h[0] >= k * 4 || h[6] >= k * 4);
      };
      const line = (get) => {
        let color = false;
        let run = 0;
        const h = [0, 0, 0, 0, 0, 0, 0];
        for (let i = 0; i < size; i++) {
          if (get(i) === color) {
            run++;
            if (run === 5) score += 3;
            else if (run > 5) score++;
          } else {
            addHistory(run, h);
            if (!color && finderLike(h)) score += 40;
            color = get(i);
            run = 1;
          }
        }
        addHistory(run, h);
        if (color) addHistory(0, h); // a light run past the edge
        if (finderLike(h)) score += 40;
      };
      for (let y = 0; y < size; y++) line((x) => mod[y][x]);
      for (let x = 0; x < size; x++) line((y) => mod[y][x]);
      let dark = 0;
      for (let y = 0; y < size; y++) {
        for (let x = 0; x < size; x++) {
          if (mod[y][x]) dark++;
          if (y < size - 1 && x < size - 1) {
            const c = mod[y][x];
            if (c === mod[y][x + 1] && c === mod[y + 1][x] && c === mod[y + 1][x + 1]) score += 3;
          }
        }
      }
      const total = size * size;
      score += (Math.ceil(Math.abs(dark * 20 - total * 10) / total) - 1) * 10;
      return score;
    };
    let best = 0;
    let bestScore = Infinity;
    for (let m = 0; m < 8; m++) {
      applyMask(m);
      formatBits(m);
      const s = penalty();
      if (s < bestScore) { best = m; bestScore = s; }
      applyMask(m);
    }
    applyMask(best);
    formatBits(best);
    return { size, version: ver, ecc: Object.keys(QR_ECC)[e], mask: best, dark: (x, y) => mod[y][x] };
  }

  // ------------------------------------------------------------- QrCode (RFC 021)
  /**
   * A QR code on a light plate (dark modules in both themes), a caption and a typed fallback, never the code alone.
   * data: the text to encode (a support link or a product identifier). ecc: 'L' | 'M' (default) | 'Q' | 'H'. label: the
   * accessible name. caption: what scanning does. meta: the same thing to type by hand (a code, a network name).
   * state: 'ready' | 'loading' (spinner on the plate, aria-busy) | 'expired' (dimmed, caption says so, Refresh).
   * onRefresh(el): the Refresh button's action. Methods: setData(text), setMeta(text), setState(state).
   * Modules are whole pixels: the plate is the largest multiple of (modules + quiet zone) inside qr-code.size.
   */
  const QR_QUIET = 4; // modules of light margin on every side, from the standard
  function qrCode({ data = '', ecc = 'M', label, caption, meta, state = 'ready', onRefresh } = {}) {
    const svgNs = 'http://www.w3.org/2000/svg';
    const svg = document.createElementNS(svgNs, 'svg');
    svg.setAttribute('class', 'nn-qr-code__code');
    svg.setAttribute('role', 'img');
    svg.setAttribute('shape-rendering', 'crispEdges');
    const path = document.createElementNS(svgNs, 'path');
    path.setAttribute('class', 'nn-qr-code__modules');
    svg.append(path);
    const plate = el('div', { class: 'nn-qr-code__plate' }, svg);
    const captionEl = el('p', { class: 'nn-qr-code__caption' });
    const metaEl = el('p', { class: 'nn-qr-code__meta' });
    const refresh = button({ variant: 'secondary', size: 'sm', icon: 'refresh', label: t('qr.refresh'), onClick: () => { if (onRefresh) onRefresh(root); } });
    const actionEl = el('div', { class: 'nn-qr-code__action' }, refresh);
    const root = el('figure', { class: 'nn-qr-code' }, plate, el('figcaption', { class: 'nn-qr-code__text' }, captionEl, metaEl), actionEl);
    let code = null;
    let current = state;

    function fit() {
      if (!code) return;
      const box = plate.clientWidth;
      const cells = code.size + 2 * QR_QUIET;
      const px = Math.max(1, Math.floor(box / cells)) * cells; // whole pixels per module
      svg.setAttribute('width', String(px));
      svg.setAttribute('height', String(px));
    }
    function draw() {
      code = data ? qrEncode(data, ecc) : null;
      if (!code) {
        path.setAttribute('d', '');
        if (data) console.warn(`NN.qrCode: ${new TextEncoder().encode(data).length} bytes do not fit a QR code at level ${ecc}`);
        return;
      }
      const cells = code.size + 2 * QR_QUIET;
      svg.setAttribute('viewBox', `0 0 ${cells} ${cells}`);
      let d = '';
      for (let y = 0; y < code.size; y++) {
        for (let x = 0; x < code.size; x++) if (code.dark(x, y)) d += `M${x + QR_QUIET} ${y + QR_QUIET}h1v1h-1z`;
      }
      path.setAttribute('d', d);
      root.dataset.version = String(code.version);
      root.dataset.ecc = code.ecc; // may be higher than asked: raised when it costs no extra modules
      fit();
    }
    function sync() {
      const loading = current === 'loading';
      const expired = current === 'expired';
      root.setAttribute('aria-busy', loading ? 'true' : 'false');
      if (expired) root.setAttribute('data-expired', ''); else root.removeAttribute('data-expired');
      svg.setAttribute('aria-label', label || caption || t('qr.label'));
      plate.querySelector('.nn-spinner')?.remove();
      if (loading) plate.append(spinner({ label: t('qr.loading') }));
      captionEl.textContent = expired ? t('qr.expired') : (caption || '');
      captionEl.hidden = !captionEl.textContent;
      metaEl.textContent = expired ? '' : (meta || '');
      metaEl.hidden = !metaEl.textContent;
      actionEl.hidden = !expired;
    }
    root.setData = (text) => { data = text; draw(); return root; };
    root.setMeta = (text) => { meta = text; sync(); return root; };
    root.setState = (s) => { current = s; sync(); return root; };
    if (typeof ResizeObserver === 'function') new ResizeObserver(fit).observe(plate);
    draw();
    sync();
    return root;
  }

  // ------------------------------------------------------------- Banner (RFC 002)
  /**
   * A persistent status row at the top of the content area: a warning until it clears (§9), an acknowledged alarm
   * that is still active, a system notice. status: 'info' | 'warning' | 'critical'; the icon defaults to the
   * status's shape and is named by the status word (a screen reader hears the level). meta: the time (and source).
   * action: { label, onClick }, one ghost button. No close button: whoever raised it removes it when it clears.
   */
  const STATUS_ICONS = { info: 'info', warning: 'warning', critical: 'error' };
  function banner({ status = 'info', icon: glyph, title, meta, action } = {}) {
    const mark = icon(glyph || STATUS_ICONS[status], 'nn-banner__icon');
    mark.removeAttribute('aria-hidden');
    mark.setAttribute('role', 'img');
    mark.setAttribute('aria-label', t(`status.${status}`));
    return el('div', { class: 'nn-banner', role: status === 'info' ? 'status' : 'alert', 'data-status': status },
      mark,
      el('p', { class: 'nn-banner__title', text: title }),
      meta ? el('span', { class: 'nn-banner__meta', text: meta }) : '',
      action ? el('div', { class: 'nn-banner__action' },
        button({ variant: 'ghost', size: 'sm', label: action.label, onClick: action.onClick })) : '');
  }

  // ------------------------------------------------------------- Toast (RFC 002)
  /**
   * A short message over the bottom of the screen that hides itself: an info event (§9) or a failed command from a
   * control without a status line of its own (§6.2). status: 'info' | 'error'. Returns the element, shown in place
   * as it is. .show() puts it on screen, replacing the toast there at once, and hides it after toast.duration (§9:
   * 3 s; 0 = until .hide()): in the top layer (a manual popover over the page), or appended to `host` when given
   * (a screen that is not the whole page, as in a specimen). It never takes a tap or the focus.
   */
  let toastOnScreen = null;
  const cssVar = (name) => getComputedStyle(document.documentElement).getPropertyValue(name).trim();
  const cssMs = (name) => parseFloat(cssVar(name));
  const fade = (node, from, to, phase) => node.animate([{ opacity: from }, { opacity: to }], {
    duration: cssMs(`--nn-motion-duration-${phase}`),
    easing: cssVar(phase === 'enter' ? '--nn-motion-easing-standard' : '--nn-motion-easing-exit'),
  });
  function toast({ status = 'info', icon: glyph, text } = {}) {
    const root = el('div', { class: 'nn-toast', role: status === 'error' ? 'alert' : 'status', 'data-status': status },
      glyph ? icon(glyph, 'nn-toast__icon') : '',
      el('p', { class: 'nn-toast__text', text }));
    let timer = 0;
    let host = null;
    root.show = ({ duration = cssMs('--nn-toast-duration'), host: into = null } = {}) => {
      // The one on screen goes at once: two fades never share the same place (playbook §10).
      if (toastOnScreen && toastOnScreen !== root) toastOnScreen.hide(true);
      toastOnScreen = root;
      host = into;
      if (host) {
        host.append(root);
        fade(root, 0, 1, 'enter');
      } else {
        root.popover = 'manual';
        if (!root.isConnected) document.body.append(root);
        if (!root.matches(':popover-open')) root.showPopover();
      }
      clearTimeout(timer);
      if (duration > 0) timer = setTimeout(() => root.hide(), duration);
    };
    root.hide = (now = false) => {
      clearTimeout(timer);
      if (toastOnScreen === root) toastOnScreen = null;
      if (now) root.remove();
      else if (host) fade(root, 1, 0, 'exit').finished.then(() => { if (toastOnScreen !== root) root.remove(); });
      else if (root.matches(':popover-open')) root.hidePopover(); // fades out, then leaves the page
    };
    root.addEventListener('transitionend', () => {
      if (root.popover && !root.matches(':popover-open')) root.remove();
    });
    return root;
  }

  // ------------------------------------------------------------- StatusBar
  /**
   * The line at the top of every screen (RFC 004): the clock, then the indicators. items: [{ id, icon, label,
   * status: 'info' | 'warning' | 'critical' (colors the icon), name (what a screen reader says; defaults to the
   * label), onClick (makes it a button), disabled }]. It decides nothing: the AppShell passes the time and the items.
   * .update({ time, items }) changes them in place; an item keeps its element (and its focus) while its id stays.
   */
  function statusBar({ time = '', items = [] } = {}) {
    const timeEl = el('span', { class: 'nn-status-bar__time', text: time });
    const itemsEl = el('div', { class: 'nn-status-bar__items' });
    const root = el('header', { class: 'nn-status-bar' }, timeEl, itemsEl);

    function patch(node, { icon: glyph, label, status, name, disabled }) {
      if (status) node.dataset.status = status;
      else delete node.dataset.status;
      const words = name || label;
      if (node.tagName === 'BUTTON') {
        node.disabled = !!disabled;
        if (words) node.setAttribute('aria-label', words);
        else node.removeAttribute('aria-label');
      } else if (words) {
        node.setAttribute('role', 'img');
        node.setAttribute('aria-label', words);
        node.removeAttribute('aria-hidden');
      } else {
        node.removeAttribute('role');
        node.removeAttribute('aria-label');
        node.setAttribute('aria-hidden', 'true'); // a neutral icon says nothing
      }
      node.replaceChildren(icon(glyph, 'nn-status-bar__icon'), label ? el('span', { class: 'nn-status-bar__label', text: label }) : '');
    }

    function make(item) {
      const node = item.onClick
        ? el('button', { type: 'button', class: 'nn-status-bar__item' })
        : el('span', { class: 'nn-status-bar__item' });
      if (item.onClick) node.addEventListener('click', () => node.onTap && node.onTap());
      return node;
    }

    root.update = ({ time: next, items: list } = {}) => {
      if (next !== undefined) timeEl.textContent = next;
      if (!list) return;
      const old = new Map([...itemsEl.children].map((n) => [n.dataset.id, n]));
      const nodes = list.map((item) => {
        let node = old.get(String(item.id));
        if (!node || (node.tagName === 'BUTTON') !== !!item.onClick) node = make(item);
        node.dataset.id = item.id;
        node.onTap = item.onClick;
        patch(node, item);
        return node;
      });
      // Only what changed moves: a node taken out of the page loses its focus.
      for (const n of old.values()) if (!nodes.includes(n)) n.remove();
      nodes.forEach((n, i) => { if (itemsEl.children[i] !== n) itemsEl.insertBefore(n, itemsEl.children[i] || null); });
    };
    root.update({ items });
    return root;
  }

  // ------------------------------------------------------------- Device command (stands in for a Module)
  /**
   * Simulated device round-trip. outcome: 'ack' | 'error' | 'timeout'.
   * Resolves on ack; rejects with the outcome otherwise. Real modules send MQTT and wait for the reported state.
   */
  function command(outcome = 'ack', latency = 900) {
    return new Promise((resolve, reject) => {
      const wait = outcome === 'timeout' ? latency * 3 : latency;
      setTimeout(() => (outcome === 'ack' ? resolve() : reject(outcome)), wait);
    });
  }

  /**
   * Desired/reported statechart for an on/off device (playbook §6.2):
   *   tap -> pending (show desired) -> ack: reported = desired | error/timeout: revert + message
   */
  function bindOnOff(card, { getOutcome, onActive }) {
    return (next) => {
      const before = card.dataset.active === 'true';
      card.update({ active: next, pending: true, error: false, statusText: t(next ? 'turningOn' : 'turningOff') });
      command(getOutcome())
        .then(() => {
          card.update({ pending: false, statusText: t(next ? 'running' : 'off') });
          if (onActive) onActive(next);
        })
        .catch((reason) => card.update({
          active: before,
          pending: false,
          error: true,
          statusText: t(reason === 'timeout' ? 'stateNoResponse' : 'stateRejected'),
        }));
    };
  }

  /** Small radio group for specimen controls (simulation outcome etc). */
  function choice(name, options, current, onSelect) {
    const group = el('div', { class: 'ds-seg', role: 'radiogroup', 'aria-label': name });
    const render = (value) => {
      group.replaceChildren(...options.map(([v, text]) => el('button', {
        type: 'button', class: 'ds-seg__item', role: 'radio', 'aria-checked': String(v === value), text,
        onclick: () => { render(v); onSelect(v); },
      })));
    };
    render(current);
    return group;
  }

  /** Full-frame clock with optional status content and a separate wake target (RFC 022). */
  function idleFace({ time, date, dateTime, status, night = false, onWake, state = 'default' } = {}) {
    const timeEl = el('time', { class: 'nn-idle-face__time' });
    const dateEl = el('time', { class: 'nn-idle-face__date' });
    const statusEl = el('div', { class: 'nn-idle-face__status' });
    const content = el('div', { class: 'nn-idle-face__content' }, timeEl, dateEl, statusEl);
    const root = el('div', { class: 'nn-idle-face' }, content);
    if (onWake) {
      root.append(el('button', {
        class: 'nn-idle-face__wake', type: 'button', 'aria-label': t('idle.wake'),
        disabled: state === 'disabled',
        'data-state': FORCED.includes(state) ? state : null,
        onclick: (event) => {
          event.preventDefault();
          event.stopPropagation();
          onWake();
        },
      }));
    }
    root.setContent = ({ time, date, dateTime, status, night = false } = {}) => {
      root.classList.toggle('nn-idle-face--night', night);
      content.hidden = !time && !date && !status;
      timeEl.hidden = !time;
      dateEl.hidden = !date;
      timeEl.textContent = time ?? '';
      dateEl.textContent = date ?? '';
      for (const node of [timeEl, dateEl]) {
        if (dateTime) node.dateTime = dateTime;
        else node.removeAttribute('datetime');
      }
      statusEl.hidden = !status;
      statusEl.replaceChildren(...(status ? [status] : []));
    };
    root.setContent({ time, date, dateTime, status, night });
    return root;
  }

  function bubble(props) {
    const role = el('div', { class: 'nn-bubble__role' });
    const body = el('p', { class: 'nn-bubble__text' });
    const node = el('article', { class: 'nn-bubble' }, role, body);
    node.setMessage = ({ speaker, text, suffix, partial = false }) => {
      role.textContent = suffix ? speaker + ' · ' + suffix : speaker;
      body.textContent = text;
      node.setAttribute('aria-label', role.textContent);
      node.setAttribute('aria-busy', String(partial));
    };
    node.setMessage(props);
    return node;
  }


  function duration(ms) {
    const total = Math.max(0, Math.floor(ms / 1000));
    const hours = Math.floor(total / 3600);
    const minutes = Math.floor(total / 60) % 60;
    const pair = (value) => value < 10 ? num(0) + num(value) : num(value);
    return (hours ? num(hours) + ':' + pair(minutes) : num(minutes)) + ':' + pair(total % 60);
  }

  /** A video as a card, or as a row in the list of the next videos (RFC 028). update({ image, watched }) works in place. */
  function videoCard({ layout = 'card', state = 'default', title, channel, duration_s, live, onOpen, ...props }) {
    const row = layout === 'row';
    const part = (name, ...children) => el('span', { class: 'nn-video-card__' + name }, ...children);
    const length = live ? t('media.live') : duration_s == null ? '' : duration(duration_s * 1000);
    const meta = row ? length : channel;
    const plate = part('image');
    const chip = !row && length ? part('badge', badge({ text: length })) : '';
    const track = part('track');
    const root = el('button', { class: 'nn-video-card' + (row ? ' nn-video-card--row' : ''), type: 'button',
      disabled: state === 'disabled', 'data-state': FORCED.includes(state) ? state : null },
      plate, part('body', el('span', { class: 'nn-video-card__title', text: title }),
        meta ? el('span', { class: 'nn-video-card__meta', text: meta }) : ''));
    root.update = (next) => {
      props = { ...props, ...next };
      const { image, watched } = props;
      plate.replaceChildren(image ? el('img', { class: 'nn-video-card__image', src: image, alt: '' }) : icon('play_circle', ''),
        ...(chip ? [chip] : []));
      root.removeAttribute('aria-label');
      if (row || !(watched > 0)) return;
      track.style.setProperty('--_watched', Math.min(watched, 100) + '%');
      plate.append(track);
      root.setAttribute('aria-label', [title, meta, length, t('media.watched', { n: num(watched) })].filter(Boolean).join(', '));
    };
    root.update({});
    if (onOpen) root.addEventListener('click', () => onOpen(plate));
    return root;
  }

  /** A channel as a card or a row (RFC 033). update(props) works in place and keeps the picture. */
  function channelTile({ layout = 'card', state = 'default', onOpen, ...props }) {
    const row = layout === 'row';
    const part = (name, node = 'span') => el(node, { class: 'nn-channel-tile__' + name });
    const number = part('number');
    const plate = part('image');
    const title = part('title');
    const meta = part('meta');
    const track = part('track');
    const mark = icon('', 'nn-channel-tile__mark');
    const body = part('body');
    body.append(title, meta);
    const root = el('button', { class: 'nn-channel-tile' + (row ? ' nn-channel-tile--row' : ''), type: 'button',
      disabled: state === 'disabled', 'data-state': FORCED.includes(state) ? state : null });
    let shown;
    root.append(...(row ? [number] : []), plate, body);
    root.update = (next) => {
      props = { ...props, ...next };
      const favorite = props.favorite && !(row && props.current);
      number.textContent = num(props.number);
      title.textContent = row ? props.name : num(props.number) + '. ' + props.name;
      meta.textContent = props.meta ?? '';
      meta.hidden = !props.meta;
      if (!row && props.progress != null) {
        track.style.setProperty('--_progress', props.progress + '%');
        body.append(track);
      } else track.remove();
      mark.textContent = favorite ? 'star' : 'equalizer';
      if (favorite || (row && props.current)) body.before(mark);
      else mark.remove();
      if (props.current) root.setAttribute('aria-current', 'true');
      else root.removeAttribute('aria-current');
      root.setAttribute('aria-label', [num(props.number) + '. ' + props.name, props.meta,
        props.favorite ? t('media.favorite') : ''].filter(Boolean).join(', '));
      if (shown !== undefined && shown === props.image) return;
      shown = props.image;
      plate.replaceChildren(props.image ? el('img', { class: 'nn-channel-tile__image', src: props.image, alt: '' })
        : icon('tv', ''));
    };
    root.update({});
    if (onOpen) root.addEventListener('click', () => onOpen(plate));
    return root;
  }

  /** A filter row of any length (RFC 031). options: [{ value, label, icon, state }]. */
  function chips({ label, options = [], value, onChange } = {}) {
    const root = el('div', { class: 'nn-chips', role: 'radiogroup', 'aria-label': label || null });
    const buttons = options.map((o, i) => el('button', {
      type: 'button', class: 'nn-chips__option', role: 'radio', disabled: o.state === 'disabled',
      'data-state': FORCED.includes(o.state) ? o.state : null,
      onclick: () => pick(o.value),
      onkeydown: (event) => {
        const step = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[event.key];
        if (!step) return;
        event.preventDefault();
        const next = (i + step + options.length) % options.length;
        pick(options[next].value);
        buttons[next].focus();
      },
    }, el('span', { class: 'nn-chips__pill' }, o.icon ? icon(o.icon, 'nn-chips__icon') : '',
      el('span', { text: o.label }))));
    root.append(...buttons);
    root.select = (next) => {
      value = next;
      buttons.forEach((b, i) => {
        const on = options[i].value === value;
        b.setAttribute('aria-checked', String(on));
        b.tabIndex = on ? 0 : -1;
        if (!on || !root.isConnected) return;
        const left = b.offsetLeft - root.offsetLeft;
        if (left < root.scrollLeft) root.scrollLeft = left;
        else root.scrollLeft = Math.max(root.scrollLeft, left + b.offsetWidth - root.clientWidth);
      });
    };
    const pick = (next) => {
      if (next === value) return;
      root.select(next);
      onChange?.(next);
    };
    root.select(value);
    return root;
  }

  /**
   * An action on the scrim over video (RFC 032). expanded: null when it opens nothing. on: null when it does not switch.
   * shape: 'round' or 'round-lg' for the buttons in the middle of the picture.
   */
  function mediaAction({ glyph, label, ariaLabel, expanded = null, favorite = null, on = null, shape = null, state = 'default', onClick } = {}) {
    const mark = icon(glyph, 'nn-media-action__icon');
    const root = el('button', { class: 'nn-media-action' + (shape ? ' nn-media-action--' + shape : ''), type: 'button', disabled: state === 'disabled',
      'aria-label': label ? null : ariaLabel, 'data-state': FORCED.includes(state) ? state : null,
      onclick: onClick }, mark, label ? el('span', { class: 'nn-media-action__label', text: label }) : '');
    root.update = (next = {}) => {
      if ('glyph' in next) mark.textContent = next.glyph;
      if ('expanded' in next) expanded = next.expanded;
      if ('favorite' in next) favorite = next.favorite;
      if (expanded !== null) root.setAttribute('aria-expanded', String(expanded));
      if ('on' in next) on = next.on;
      if ('disabled' in next) root.disabled = next.disabled;
      if ((favorite ?? on) !== null) root.setAttribute('aria-pressed', String(favorite ?? on));
      root.classList.toggle('nn-media-action--favorite', Boolean(favorite));
    };
    root.update();
    return root;
  }

  // ------------------------------------------------------------- CaroBoard (RFC 034)
  /**
   * cells: 225 of 'x', 'o' or null. last, aim: a cell or null. line: the winning cells. onTouch(type, x, y) reports
   * press, move, release and cancel in cells from the top left. onStep(rows, columns) and onPlay() come from the keyboard.
   */
  function caroBoard({ cells = [], last = null, line = [], aim = null, disabled = false, label, state, onTouch, onStep, onPlay } = {}) {
    const SIZE = 15;
    const place = (cell) => `--_row:${Math.floor(cell / SIZE)};--_column:${cell % SIZE}`;
    const root = el('div', { class: 'nn-caro-board', role: 'application', tabindex: '0',
      'data-state': FORCED.includes(state) ? state : null });
    const cross = () => {
      const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
      svg.setAttribute('class', 'nn-caro-board__piece');
      for (const [y1, y2] of [['0', '100%'], ['100%', '0']]) {
        const stroke = document.createElementNS(svg.namespaceURI, 'line');
        for (const [name, value] of Object.entries({ x1: '0', x2: '100%', y1, y2 })) stroke.setAttribute(name, value);
        svg.append(stroke);
      }
      return svg;
    };
    const shown = new Map(); // cell -> { key, node }: an update touches only the cells that look different.
    function draw(cell, piece, mark) {
      const key = piece ? `${piece} ${mark}` : null;
      if ((shown.get(cell)?.key ?? null) === key) return;
      shown.get(cell)?.node.remove();
      shown.delete(cell);
      if (!key) return;
      const node = el('span', { class: 'nn-caro-board__cell', style: place(cell), 'data-piece': piece, 'data-mark': mark },
        piece === 'x' ? cross() : el('span', { class: 'nn-caro-board__piece' }));
      root.append(node);
      shown.set(cell, { key, node });
    }
    const lines = ['row', 'column'].map((axis) => el('span', { class: 'nn-caro-board__line', 'data-axis': axis }));
    root.update = (next = {}) => {
      ({ cells, last, line, aim, disabled, label } = { cells, last, line, aim, disabled, label, ...next });
      for (let cell = 0; cell < SIZE * SIZE; cell++) {
        const mark = cell === aim ? 'aim' : line.includes(cell) ? 'win' : cell === last ? 'last' : null;
        draw(cell, cell === aim ? 'x' : cells[cell] ?? null, mark);
      }
      if (aim === null) for (const node of lines) node.remove();
      else {
        for (const node of lines) node.style.cssText = place(aim);
        root.prepend(...lines);
      }
      root.setAttribute('aria-disabled', String(disabled));
      root.setAttribute('aria-label', [label, aim === null ? null : t('caro.cell',
        { row: num(Math.floor(aim / SIZE) + 1), column: num(aim % SIZE + 1) })].filter(Boolean).join(' · '));
    };
    let pointer = null;
    const report = (type, event) => {
      const r = root.getBoundingClientRect();
      const cell = parseFloat(getComputedStyle(root).getPropertyValue('--nn-caro-board-cell')) * r.width / root.offsetWidth;
      onTouch?.(type, (event.clientX - r.left) / cell, (event.clientY - r.top) / cell);
    };
    root.addEventListener('pointerdown', (event) => {
      if (pointer !== null || event.button !== 0) return;
      pointer = event.pointerId;
      root.setPointerCapture(pointer);
      report('press', event);
    });
    root.addEventListener('pointermove', (event) => { if (event.pointerId === pointer) report('move', event); });
    for (const [name, type] of [['pointerup', 'release'], ['pointercancel', 'cancel']]) {
      root.addEventListener(name, (event) => {
        if (event.pointerId !== pointer) return;
        pointer = null;
        report(type, event);
      });
    }
    root.addEventListener('keydown', (event) => {
      const step = { ArrowUp: [-1, 0], ArrowDown: [1, 0], ArrowLeft: [0, -1], ArrowRight: [0, 1] }[event.key];
      if (step) onStep?.(...step);
      else if (event.key === 'Enter' || event.key === ' ') onPlay?.();
      else return;
      event.preventDefault();
    });
    root.update();
    return root;
  }

  window.NN = { videoCard, channelTile, chips, mediaAction, caroBoard, duration, bubble, button, toggle, checkbox, slider, setpoint, stepper, input, keyboard, list, listItem, progress, spinner, skeleton, badge, statusDot, emptyState, segmented, navRail, deviceCard, statTile, sparkline, arc, dialog, sheet, picker, calendar, qrCode, qrEncode, banner, toast, statusBar, idleFace, command, bindOnOff, bindChoice, bindSetpoint, choice, icon, t, num, locale, MESSAGES };
})();
