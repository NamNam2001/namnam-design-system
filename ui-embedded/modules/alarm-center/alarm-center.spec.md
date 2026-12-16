# AlarmCenter LVGL port

[RFC 003](../../../design/rfcs/003-alarm-center.md) defines the statechart. [nn_alarm_center.c](nn_alarm_center.c) consumes P1 alarm events and projects the dialog, banner, count, highest severity and buzzer intent. It borrows model record text and holds the newest 50 history entries in a fixed ring.

- A warning enters the banner order on raise and leaves on clear.
- A critical raise latches a modal request. Clearing the condition records its clear time and keeps its request in the queue. Acknowledgment removes a cleared critical condition. An active condition that was acknowledged moves to the banner order until clear.
- Repeat raises update the condition in place. A cleared, latched condition logs another raise when it becomes active again.
- The oldest unacknowledged critical condition owns the dialog and keeps the buzzer intent active. Among active conditions that qualify for a banner, highest severity wins and the newest wins within a severity.
- Info goes to history. It raises a Toast only while the critical queue is empty. Presenting a critical alarm removes the owned Toast and releases any existing confirmation without activating its action.

[nn_alarm_center_lvgl.c](nn_alarm_center_lvgl.c) composes Dialog, Banner, Toast and List. The owner supplies a banner slot and an optional scrollable history slot. The shell owns the alarm overlay on its screen and delivers Acknowledge intent to the reducer. Model adapters retain borrowed strings as long as any active record or history entry refers to them. A full backing array returns FULL to the caller without evicting a latched condition.

The simulator checks the eight browser scenario names against its compiled registry. The AlarmCenter specimens exercise the empty, latched, queued, banner and info states. The live AlarmCenter offers warnings, critical raises, latching, queueing, info, clear, reset and EN/VI controls.
