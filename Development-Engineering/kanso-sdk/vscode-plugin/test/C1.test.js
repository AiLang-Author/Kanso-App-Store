'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const hints = require('../lib/hints');
const { run } = require('../lib/run');

function of(text, file = '/tmp/Sample.cpp', scope = 'application') {
	return hints.inspect([{ file, text }], { scope });
}

function codes(text, file) {
	return of(text, file).map(one => one.code);
}

const WINDOW = `
class MainWindow : public BWindow {
public:
	MainWindow()
		:
		BWindow(BRect(100, 100, 400, 300), "T", B_TITLED_WINDOW, 0)
	{
		SetViewColor(216, 216, 216);
		BLayoutBuilder::Group<>(this, B_VERTICAL)
			.Add(new BButton(BRect(10, 20, 80, 40), "b", "B", NULL))
			.Add(new BButton(BRect(0, 0, 0, 0), "z", "Z", NULL));
	}
	void MessageReceived(BMessage* message) {
		switch (message->what) {
			default:
				break;
		}
	}
};
`;

test('a sent message handled in another file is quiet', () => {
	const found = hints.inspect([
		{ file: '/app/a.cpp', text: 'static const uint32 kPressed = \'prss\';\nvoid Send() { new BMessage(kPressed); }\n' },
		{ file: '/app/b.cpp', text: 'void On(BMessage* message) { switch (message->what) { case kPressed: break; } }\n' },
	]);
	assert.deepEqual(found, []);
});

test('a four-character code and its constant are the same message', () => {
	const found = hints.inspect([
		{ file: '/app/a.cpp', text: 'void Send() { PostMessage(\'prss\'); }\n' },
		{ file: '/app/b.h', text: 'static const uint32 kPressed = \'prss\';\n' },
		{ file: '/app/b.cpp', text: 'void On(BMessage* message) { if (message->what == kPressed) {} }\n' },
	]);
	assert.deepEqual(found, []);
	const missed = of('static const uint32 kPressed = \'prss\';\nvoid Send() { PostMessage(kPressed); }\n');
	assert.equal(missed.length, 1);
	assert.equal(missed[0].code, 'message-unhandled');
	assert.match(missed[0].message, /Nothing in this application handles kPressed/);
	assert.match(missed[0].message, /another application/);
});

test('a kit message and a variable are not warnings', () => {
	const text = `
		void Send(BMessage* msg) {
			new BMessage(B_QUIT_REQUESTED);
			PostMessage(B_QUIT_REQUESTED);
			SendMessage(msg);
			BMessage copy(msg);
		}
	`;
	assert.deepEqual(codes(text), []);
});

test('one file says so, instead of claiming the whole application', () => {
	const found = of('void Send() { PostMessage(kPressed); }\n', '/tmp/a.cpp', 'file');
	assert.match(found[0].message, /Nothing in this file handles kPressed/);
	assert.match(found[0].message, /another file/);
});

test('MessageReceived without the base class, and the fix', () => {
	const found = of(WINDOW).filter(one => one.code === 'message-base');
	assert.equal(found.length, 1);
	assert.match(found[0].message, /BWindow::MessageReceived/);
	assert.match(found[0].fix.text, /BWindow::MessageReceived\(message\)/);
	assert.match(found[0].fix.text, /default:/);
	const quiet = `
		void MainWindow::MessageReceived(BMessage* message) {
			switch (message->what) {
				case kPressed: break;
			}
			BWindow::MessageReceived(message);
		}
	`;
	assert.ok(!codes(quiet).includes('message-base'));
	const inDefault = `
		class MainWindow : public BWindow {
			void MessageReceived(BMessage* message) {
				switch (message->what) {
					default:
						BWindow::MessageReceived(message);
						break;
				}
			}
		};
	`;
	assert.ok(!codes(inDefault).includes('message-base'));
	const notAHandler = `
		class CanvasState {
			bool MessageReceived(BMessage* message) { return false; }
		};
		class BackupTask {
			void MessageReceived(BMessage* msg) {}
		};
	`;
	assert.ok(!codes(notAHandler).includes('message-base'));
});

test('a message that is built but not sent is quiet', () => {
	const built = `
		void F() {
			BMessage dummy(kPressed);
			DragMessage(&dummy);
			new BMessage(KIND);
		}
		class BOption : public BMessage {
			BOption() : BMessage('pref') {}
		};
	`;
	assert.deepEqual(codes(built), []);
	const sent = `
		void F() {
			BMessage select('Tsel');
			target.SendMessage(&select);
		}
	`;
	assert.ok(codes(sent).includes('message-unhandled'));
	assert.ok(codes('void F() { new BMenuItem("Open", new BMessage(kOpenFile)); }\n')
		.includes('message-unhandled'));
	const cast = `
		void Send() { new BMenuItem("L", new BMessage(kPressed)); }
		void On(BMessage* message) { switch (message->what) { case (uint32)kPressed: break; } }
	`;
	assert.deepEqual(codes(cast), []);
	assert.deepEqual(codes('void F() { new BMenuItem("A", new BMessage(\'dmmy\')); }\n'), []);
	const disabled = `
		void F() {
			BMenuItem* item = new BMenuItem("Page Setup", new BMessage(M_PRINT));
			item->SetEnabled(false);
		}
	`;
	assert.deepEqual(codes(disabled), []);
	assert.deepEqual(codes('void F() { new BButton("b", "B", new BMessage(\'none\')); }\n'), []);
});

test('colours: a fixed grey, not a picture, a game or a drawing', () => {
	const found = of(WINDOW).filter(one => one.code === 'color-number');
	assert.equal(found.length, 1);
	assert.match(found[0].message, /ui_color/);
	assert.equal(found[0].fix.text, 'SetViewUIColor(B_PANEL_BACKGROUND_COLOR)');
	assert.deepEqual(codes('void F() { SetViewColor(200, 30, 30); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR)); }\n'), []);
	assert.deepEqual(codes('void View::Draw(BRect r) { SetViewColor(216, 216, 216); }\n'), []);
	assert.deepEqual(codes('void F() { SetLowColor(0, 0, 0); }\n'), []);
	assert.deepEqual(codes('void F() { SetLowColor(255, 255, 255); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(0, 0, 0); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(255, 255, 255); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(245, 247, 250); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(20, 20, 20); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(176, 176, 176); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(200, 200, 200); }\n'), []);
	assert.deepEqual(codes('void F() { SetViewColor(250, 250, 250); }\n'), []);
	assert.ok(codes('void F() { SetViewColor(222, 222, 222); }\n').includes('color-number'));
	const picture = `
		void F() {
			BeginPicture(new BPicture);
			SetViewColor(216, 216, 216);
			EndPicture();
		}
	`;
	assert.deepEqual(codes(picture), []);
	assert.deepEqual(codes('void F() { SetViewColor(216, 216, 216); }\n',
		'/store/Games/blocks/Board.cpp'), []);
	assert.deepEqual(codes('void F() { SetViewColor(216, 216, 216); }\n',
		'/store/Graphics-Design/paint/Canvas.cpp'), []);
	assert.deepEqual(codes('void F() { const char* s = "SetViewColor(216, 216, 216)"; }\n'), []);
});

test('a pixel rect inside a layout, and the rects that are fine', () => {
	const places = of(WINDOW).filter(one => one.code === 'layout-pixels');
	assert.equal(places.length, 1);
	assert.match(places[0].message, /window's own BRect/);
	const elsewhere = `
		void Build() {
			new BButton(BRect(10, 20, 80, 40), "b", "B", NULL);
		}
		void Layout() {
			BLayoutBuilder::Group<>(this, B_VERTICAL);
		}
	`;
	assert.ok(!codes(elsewhere).includes('layout-pixels'));
});

test('a thread that touches a view, and the plain cases that lock or send', () => {
	const bad = `
		static int32 Entry(void* data) {
			static_cast<Window*>(data)->Loop();
			return 0;
		}
		void Window::Loop() { fView->Invalidate(); }
		void Start() { spawn_thread(Entry, "w", 10, NULL); }
	`;
	assert.ok(codes(bad).includes('thread-lock'));
	const locked = `
		static int32 Worker(void* view) {
			BView* v = static_cast<BView*>(view);
			if (v->LockLooper()) {
				v->Invalidate();
				v->UnlockLooper();
			}
			return 0;
		}
		void Start() { spawn_thread(Worker, "w", 10, NULL); }
	`;
	assert.ok(!codes(locked).includes('thread-lock'));
	const posted = `
		static int32 Worker(void*) {
			BMessenger target(be_app);
			target.SendMessage(kDone);
			return 0;
		}
		void Start() { spawn_thread(Worker, "w", 10, NULL); }
	`;
	assert.ok(!codes(posted).includes('thread-lock'));
	const looper = `
		class Worker : public BLooper {
		public:
			void MessageReceived(BMessage* message) { fView->SetViewColor(0, 0, 0); }
		};
	`;
	assert.ok(codes(looper).includes('thread-lock'));
	const windowThread = `
		class MainWindow : public BWindow {
		public:
			void Draw(BRect r) { fView->Invalidate(); }
		};
	`;
	assert.ok(!codes(windowThread).includes('thread-lock'));
	const own = `
		class MoeWindow : public BLooper {
		public:
			void MessageReceived(BMessage* msg) { this->Invalidate(); }
		};
	`;
	assert.ok(!codes(own).includes('thread-lock'));
	const team = `
		static int32 ThreadFunc(void* data) {
			static_cast<CAsync*>(data)->AsyncAction();
			return 0;
		}
		void CAsync::AsyncAction() { team->Activate(); }
		void Start() { spawn_thread(ThreadFunc, "t", 10, NULL); }
	`;
	assert.ok(!codes(team).includes('thread-lock'));
});

test('// kanso-hint: off covers one line', () => {
	const trailing = 'void F() { SetViewColor(216, 216, 216); } // kanso-hint: off\n';
	assert.deepEqual(codes(trailing), []);
	const next = '// kanso-hint: off\nvoid F() { SetViewColor(216, 216, 216); }\nvoid G() { SetViewColor(222, 222, 222); }\n';
	const found = of(next);
	assert.equal(found.filter(one => one.code === 'color-number').length, 1);
	assert.equal(found[0].line, 3);
	const quoted = 'void F() { const char* s = "// kanso-hint: off"; SetViewColor(216, 216, 216); }\n';
	assert.ok(codes(quoted).includes('color-number'));
});

test('broken input does not throw', () => {
	for (const text of ['', '"', '/*', '\'', 'void MessageReceived(BMessage* m) {',
		'class {', 'SetViewColor(', 'spawn_thread(', '@NAME@', null]) {
		assert.doesNotThrow(() => hints.inspect([{ file: 'a.cpp', text: String(text) }]),
			JSON.stringify(text));
	}
	assert.deepEqual(hints.inspect(null), []);
	assert.deepEqual(hints.inspect([{ file: 1, text: 'void F() {}' }]), []);
	const samples = ['a"b\\"c"', '/*\n#define X\n*/', '// kanso-hint: off\n', '\'prss\''];
	for (const text of samples)
		assert.equal(hints.mask(text).length, text.length, JSON.stringify(text));
	const folder = path.join(__dirname, '..', 'data', 'native');
	for (const name of fs.readdirSync(folder)) {
		const text = fs.readFileSync(path.join(folder, name), 'utf8');
		assert.doesNotThrow(() => hints.inspect([{ file: name, text }]));
	}
});

test('snippets are the nine pieces, and the window is clean', () => {
	const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
	assert.equal(pkg.contributes.configuration.properties['kanso.hints'].default, true);
	assert.equal(pkg.contributes.snippets[0].path, './snippets/beapi.code-snippets');
	assert.match(fs.readFileSync(path.join(__dirname, '..', 'src', 'extension.js'), 'utf8'),
		/hints\.register\(\)/);
	const all = hints.snippets();
	assert.deepEqual(all.map(one => one.prefix), [
		'kanso-window', 'kanso-view', 'kanso-message', 'kanso-layout', 'kanso-menubar',
		'kanso-filepanel', 'kanso-looper', 'kanso-settings', 'kanso-alert']);
	for (const snippet of all) {
		const source = hints.snippetSource(snippet.body);
		assert.equal(source.includes('${'), false, snippet.prefix);
		assert.match(source, /\S/);
		assert.doesNotThrow(() => of(source, `/tmp/${snippet.prefix}.cpp`));
	}
	assert.deepEqual(of(hints.snippetSource(all[0].body), '/tmp/window.cpp'), []);
	const menu = of(hints.snippetSource(all.find(one => one.prefix === 'kanso-menubar').body),
		'/tmp/menu.cpp');
	assert.ok(menu.some(one => one.code === 'message-unhandled' && /kOpenFile/.test(one.message)));
});

test('snippets compile', async t => {
	const osDir = process.env.KANSO_OS_DIR;
	if (!osDir) {
		t.skip('KANSO_OS_DIR is not set');
		return;
	}
	const flat = path.join(osDir, 'src/kanso/libs/include/flat');
	assert.ok(fs.existsSync(path.join(flat, 'Window.h')), `no Kanso headers in ${flat}`);
	const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'kanso-c1-'));
	t.after(() => fs.rmSync(dir, { recursive: true, force: true }));
	for (const snippet of hints.snippets()) {
		const file = path.join(dir, `${snippet.prefix}.cpp`);
		fs.writeFileSync(file, hints.snippetSource(snippet.body));
		const done = await run('g++', ['-std=c++17', '-fsyntax-only', '-Wno-multichar',
			'-I', flat, file]);
		assert.equal(done.code, 0, `${snippet.prefix}\n${done.stderr}\n${done.stdout}`);
	}
});
