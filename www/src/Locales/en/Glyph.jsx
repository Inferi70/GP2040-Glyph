export default {
	'page-profile': 'Profile',
	'page-buttons': 'Button Layout',
	'page-sticks': 'Stick Values',
	'page-shields': 'Shields',
	'page-socd': 'Opposite Directions',
	'page-colors': 'Colors',
	'page-tournament': 'Tournament',
	'page-label': 'Page',
	'profile-label': 'Profile',
	'in-use-label': 'In use',
	'add-label': '+ Add Profile ({{count}} of {{max}})',
	'add-based-on': 'Based on {{name}}',
	'tournament-on': 'Tournament on',
	'tournament-off': 'Tournament off',
	'load-error': 'The settings of the Glyph could not be read.',
	'try-again': 'Try again',

	'save-label': 'Save',
	'undo-label': 'Undo changes',
	'not-saved': 'Not saved yet',
	'all-saved': 'Everything is saved',
	saving: 'Saving',
	'save-failed':
		'The Glyph did not answer, so this may not be saved. Try again.',
	'refused-title': 'Not saved. The Glyph refused these settings.',
	'refused-where': 'Profile {{name}}: {{what}}',
	'refused-turn-off': 'Turn Tournament off for {{name}} and save',
	refused: {
		json: 'The file is damaged, or not a Glyph backup.',
		profiles: 'There must be 1 to 20 Profiles.',
		activeProfile: 'The Profile in use does not exist.',
		buttonViewer: 'The setting for the playing screen is wrong.',
		name: 'The name needs 1 to 16 plain letters, digits or signs.',
		game: 'This firmware does not know the game.',
		tournament: 'The Tournament setting is wrong.',
		analogTriggers: 'The setting for how far L and R are pressed is wrong.',
		wavedash: 'The Wavedash setting is wrong.',
		rivals2Sticks: 'The Stick Set setting is wrong.',
		lastInputMode: 'This firmware does not know what to plug into.',
		lastInputType: 'This firmware does not know what to plug into.',
		buttons: 'The Button Layout has something this firmware does not know.',
		socd: 'An opposite directions setting is wrong.',
		sticks:
			'A stick value is outside 0 to 127, or one that is always needed is 0.',
		usbSticks: 'A USB stick value that is always needed is 0.',
		palette: 'The colors are wrong. The first one must stay black.',
		buttonColors: 'The colors of the buttons are wrong.',
		ruleGame: 'Only Melee has Tournament rules.',
		ruleButtons: 'Two buttons do the same, which breaks a Tournament rule.',
	},

	'offer-title': 'This breaks a Tournament rule.',
	'offer-sticks':
		'Stick values: only the values of the firmware Genesis allows.',
	'offer-shields': 'Shields: only the values of the firmware Genesis allows.',
	'offer-socd':
		'Opposite directions: as in the firmware Genesis allows. The sticks go to neutral and the D-pad sends both.',
	'offer-buttons': 'One button for each output: {{shared}}.',
	'offer-accept': 'Turn Tournament off and change it',
	'offer-refuse': 'Leave it',
	'locked-by-tournament':
		'Set by Tournament: these are the values of the firmware Genesis allows.',
	'own-values-kept':
		'Your own values are kept and come back when Tournament is off.',

	'name-label': 'Name',
	'name-help':
		"Up to 16 plain letters, digits or signs. The Glyph's screen shows it in capitals.",
	'game-label': 'Game',
	'game-help': 'Pick the game you play. Click ? to see what each one changes.',
	games: [
		'Melee',
		'Brawl / Project M',
		'Ultimate',
		'Rivals',
		'Rivals 2',
		'Smash64',
		'Fighting games',
	],
	// For each game: what it is for, then how it plays differently
	'games-explained': [
		[
			'For Melee on a GameCube, Wii or emulator. Reset gives you the values of the firmware Genesis allows, with Tournament on.',
			'Tournament: only Melee has it. It makes the Glyph follow the tournament rules, see the ? on the Tournament page.',
			'Wavedash: only Melee has it. It sets the angle of your air dodge with ModX.',
			'With Tournament off, every button does what the Stick Values page says.',
		],
		[
			'For Brawl, Project M and Project+. Reset gives you the values of HayBox, a common firmware for box controllers.',
			'Air dodge angles come from R only. Example: ModX + right + down + R gives the “+ shield” angle. The same with L gives the angle without shield.',
			'C buttons win over shield. Example: ModX + right + up + R + C up gives the C up angle, not the shield angle.',
			'Longer ledgedash: hold left and right together with ModX, and the stick goes all the way to the side as if ModX was not held. For this, set Opposite Directions for the left stick to Last one wins or First one wins.',
			'C up with C left or C right goes all the way into the corner. C down with a side uses the C-stick diagonal value, to slide off a platform.',
			'With two C buttons held, the angle is that of the first in this order: right, left, down, up. In the other games it is right, up, left, down.',
		],
		[
			'For Ultimate. Reset gives you the values of HayBox on a GameCube adapter, and on USB values that Ultimate reads the same way.',
			'Smash attacks stay straight unless you aim. Example: ModX + C right is a straight forward smash. Hold right and up on the left stick too, and it is angled up. In Melee, up alone is enough.',
			'With a shield button held, the C-stick is never angled.',
			'ModY + shield has two angles, one for each side: holding left uses “+ shield, down”, holding right uses “+ shield”. In the other games up and down decide this.',
		],
		[
			'For the first Rivals of Aether. Reset gives you the values of HayBox.',
			'No exceptions: every button does what the Stick Values page says. That also makes it a good choice for a platform fighter that is not in this list.',
		],
		[
			'For Rivals of Aether II. Reset gives you our own values.',
			'Stick Set: only Rivals 2 has it. It switches between your values and those of the official Glyph firmware.',
			'Otherwise no exceptions, as in Rivals.',
		],
		[
			'For Smash 64. Reset gives you the full stick in every direction, no ModX or ModY button, and a layout for the N64 controller of a Switch.',
			"Can also be a SNES, NES or Genesis controller on a Switch. The Glyph's menu does not offer those for the games above. They have no stick, so you move with the D-pad buttons.",
		],
		[
			'For Street Fighter, Tekken and the like. Reset gives you a layout that moves with the D-pad, with punches and kicks under your right hand. The sticks go all the way, without ModX or ModY.',
			'Can also be a SNES, NES or Genesis controller on a Switch, as Smash64 can.',
		],
	],
	'plug-label': 'Last plugged into',
	'plug-help':
		'The menu offers this when you choose the Profile. The Glyph changes it to what you used last. A GameCube or Wii is found by itself.',
	'plug-nothing': 'Nothing',
	'plug-other': 'Another input mode ({{mode}})',
	'use-label': 'Use on the Glyph',
	'copy-label': 'Copy',
	'move-up-label': 'Move up',
	'move-down-label': 'Move down',
	'reset-label': 'Reset Profile',
	'delete-label': 'Delete',
	'delete-confirm': 'Delete {{name}}?',
	'all-profiles-title': 'For all Profiles',
	'button-viewer-label':
		'Button Viewer: show pressed buttons on the playing screen',

	'buttons-intro': 'Click a button, then choose what it does.',
	'buttons-none-chosen': 'No button chosen',
	'buttons-help':
		'MB1 to MB4 also work the menu, and holding MB1 opens it. Turbo and macros do nothing while Tournament is on.',
	'function-label': 'Function',
	'function-of': 'What {{button}} does',
	console: 'Plugged into',
	'console-gets': 'It acts as',
	'consoles-help':
		'In Keyboard mode each of these is a key, which you choose on the Settings page.',
	explained: {
		modifiers:
			'Hold it to move the stick less far, to the values on the Stick Values page. Hold ModX and ModY to use the C buttons as a D-pad.',
		shields: 'Presses R part of the way. The Shields page has how far.',
		fn: 'Does nothing alone. Hold it for a hotkey, which you choose on the Settings page.',
		turbo:
			'Hold it and press a button to make that button repeat, or to make it normal again.',
		macro: 'Plays a macro, which you make on the Macros page.',
	},
	'picture-label': 'The Glyph',
	'both-do': '{{buttons}} do {{fn}}',
	groups: {
		buttons: 'Buttons',
		leftStick: 'Left stick',
		cStick: 'C-stick',
		dpad: 'D-pad',
		modifiers: 'Modifiers',
		shields: 'Shields',
		addons: 'Turbo and macros',
		more: 'More buttons',
	},
	functions: [
		'Nothing',
		'A',
		'B',
		'X',
		'Y',
		'L1',
		'Z / R1',
		'L / L2',
		'R / R2',
		'Select',
		'Start',
		'L3: press the left stick',
		'R3: press the right stick',
		'Home',
		'Capture / touchpad',
		'A3: touchpad left',
		'A4: touchpad right',
		'E1: GL on Switch 2',
		'E2: GR on Switch 2',
		'E3: extra button',
		'E4: extra button',
		'E5: extra button',
		'E6: extra button',
		'E7: extra button',
		'E8: extra button',
		'E9: extra button',
		'E10: extra button',
		'E11: extra button',
		'E12: extra button',
		'D-pad up',
		'D-pad down',
		'D-pad left',
		'D-pad right',
		'Up',
		'Down',
		'Left',
		'Right',
		'C up',
		'C down',
		'C left',
		'C right',
		'ModX',
		'ModY',
		'Light shield',
		'Mid shield',
		'Fn',
		'Turbo',
		'Macro 1',
		'Macro 2',
		'Macro 3',
		'Macro 4',
		'Macro 5',
		'Macro 6',
	],

	'wavedash-label': 'Wavedash',
	'wavedash-options': ['Legacy: 51, 30', 'Wider: 54, 25'],
	'wavedash-help':
		'ModX + diagonal + shield. Both are allowed with Tournament on.',
	'sticks-intro':
		'0 is the center, 127 the edge. An empty box uses the value for fewer buttons held.',
	'sticks-gamecube': 'GameCube / Wii',
	'sticks-usb': 'USB: every other console',
	'sticks-everywhere':
		'With Tournament or Official, a GameCube and every USB console get these same values.',
	'sticks-usb-intro':
		'Used when the Glyph is plugged into anything but a GameCube or Wii. The Glyph keeps each value as a percentage of a fully tilted stick, and every console gets that in its own steps. An empty box uses the value for fewer buttons held. Click a box, and what each console gets is below the tables.',
	'steps-label': 'Type the steps of',
	'controllers-setting': 'On the Settings page',
	'controllers-menu': "In the Glyph's menu",
	'controllers-choose': 'Choose here',
	'controllers-steps': 'Steps, center to edge',
	'controllers-gamecube': 'The GameCube / Wii tab',
	'controllers-no-stick':
		'These have no stick, so there is nothing to choose: {{names}}.',
	'sent-title': '{{label}}: {{percent}} of full tilt',
	'sent-empty': '{{label}}: empty',
	'sent-help':
		'What the Glyph sends, counted from the center. A box counts the steps to the right or up, unless it is for one direction only.',
	'steps-of': '{{steps}} of {{size}}',
	'no-right-stick': 'No right stick',
	'wider-help': 'The boxes you cannot change are set by the Wider wavedash.',
	'rivals2-sticks-label': 'Stick Set',
	'rivals2-sticks-options': ['Ours', 'Official'],
	'rivals2-sticks-help':
		'Official: the values of the official Glyph firmware 1.0.8b. They cannot be changed.',
	'official-help':
		'Official sets every box here. Your own values are kept and come back with Ours.',
	'stick-pages': ['No modifier', 'ModX', 'ModY', 'C-stick'],
	'one-direction': 'One direction',
	side: 'Side',
	'up-down': 'Up / down',
	alone: 'Alone',
	'plus-a': '+ A',
	'plus-b': '+ B',
	'plus-z': '+ Z',
	'plus-shield': '+ shield',
	'plus-shield-down': '+ shield, down',
	'plus-shield-b': '+ shield + B',
	diagonal: 'Diagonal',
	'x-y': 'X, Y',
	'b-x-y': '+ B: X, Y',
	x: 'X',
	y: 'Y',
	'c-directions': ['No C', 'C right', 'C up', 'C left', 'C down'],
	up: 'Up',
	down: 'Down',
	left: 'Left',
	right: 'Right',
	'diagonal-up': 'Diagonal up',
	'diagonal-down': 'Diagonal down',
	'diagonal-shield-up': 'Diagonal up + shield',
	'diagonal-shield-down': 'Diagonal down + shield',
	'c-with-modx': 'Side + ModX',
	'plot-label': 'Stick positions',
	'plot-diagonal': 'diagonal',
	'plot-b': '+ B',
	'plot-a': '+ A',
	'plot-shield': '+ shield',
	'plot-z': '+ Z',
	'plot-modx': '+ ModX',
	'plot-side': 'one direction',

	'reboot-unsaved':
		'Your changes on the Glyph page are not saved yet. Save them first, or they are lost when you close this page.',
	'backup-before-update':
		'Updating the firmware with USB (BOOTSEL)? Save a backup of your settings to your PC first. If something goes wrong, you can load it again.',
	'backup-open': 'Open the backup page',

	'help-label': 'Help: {{title}}',
	help: {
		game: {
			title: 'What each Game does',
			intro: [
				'The Game decides three things: what Reset Profile gives you, how some buttons work together, and which extra choices you see.',
				'Changing the Game keeps your buttons and stick values. To get the ones made for that game, use Reset Profile afterwards.',
			],
		},
		buttons: {
			title: 'What each function is on your console',
			intro: [
				'You choose a function for each button of the Glyph, and each console calls that function something else. A dash means that the console does not have it.',
				'The functions that move the sticks, and ModX and ModY, work the same on every console that has a stick.',
			],
		},
		lists: {
			title: 'GameCube values and USB values',
			intro: [
				'Every Profile keeps two lists of stick values. The Glyph uses the right one by itself, so you never have to switch.',
			],
			items: [
				[
					'GameCube / Wii',
					'Used on a GameCube, a Wii or a GameCube adapter. 0 is the center and 127 is the edge.',
				],
				[
					'USB: every other console',
					'Used on a PC, Switch, PlayStation, Xbox and everything else with a USB cable. The Glyph keeps a percentage, because each of these counts in its own steps.',
				],
				[
					'Changing a value',
					'Changes it in the open list only. To change both, change it on both tabs.',
				],
				[
					'Tournament and Official',
					'Send the GameCube values on every console, so the two tabs are hidden.',
				],
			],
		},
		steps: {
			title: 'Which steps to choose',
			intro: [
				'A controller does not say how far its stick is tilted in percent. It counts steps from the center, and each kind of controller has another number of them.',
				'Choose the console you play on. The boxes then show its steps, and you can type them. This only changes how the numbers look: the Glyph keeps one percentage for each value and uses it on every console.',
			],
			notes: [
				'“Nintendo Switch” is an older mode of GP2040-CE with larger steps. For a Switch, “Nintendo Switch Pro” is the better one.',
				'A PS3 with Wheel as its device type has finer steps than the table says. It still gets the right percentage.',
			],
		},
		boxes: {
			title: 'How to read the stick values',
			items: [
				[
					'No modifier, ModX, ModY',
					'What the left stick does without a modifier button, or while you hold ModX or ModY. With both held, the C buttons are a D-pad.',
				],
				['C-stick', 'What the C buttons do.'],
				[
					'Side, up / down',
					'You hold one direction. The value works to both sides.',
				],
				[
					'Diagonal: X, Y',
					'You hold two directions, such as right and up. X is how far to the side, Y is how far up or down.',
				],
				['C right, C up…', 'You also hold that C button.'],
				['+ A, + B', 'You also hold A or B.'],
				[
					'+ shield',
					'You also hold L, R, light shield or mid shield. In Brawl / Project M only R counts. “Down” is for the lower diagonals; in Ultimate it is for the left ones.',
				],
				[
					'An empty box',
					'Has no value of its own. The Glyph uses the next one that fits, in the order below.',
				],
				[
					'More than one fits',
					'The first that has a value counts. One direction: A, shield, B (only to the side), alone. Diagonal: shield, A, C with B, C, B, alone. With shield and B held, a “+ B” to the side replaces the X of the shield value, unless “+ shield + B” has one. In Brawl / Project M, C comes before shield.',
				],
				[
					'The picture',
					'A dot for each value, in the colors listed under it. The outer circle is the edge.',
				],
			],
		},
		wavedash: {
			title: 'Wavedash',
			intro: [
				'The left stick while you hold ModX, a diagonal and a shield button. That is the angle of your air dodge into the ground.',
			],
			items: [
				['Legacy: 51, 30', 'The steeper angle.'],
				[
					'Wider: 54, 25',
					'A flatter angle, which slides further. Its boxes on the ModX page are locked.',
				],
			],
			notes: [
				'With Tournament on, the Ruleset may still change the angle: see the ? on the Tournament page.',
			],
		},
		'stick-set': {
			title: 'Stick Set',
			items: [
				['Ours', 'The values on this page, which you can change.'],
				[
					'Official',
					'The values of the official Glyph firmware 1.0.8b, the same on every console. They are locked. Your own values are kept and come back with Ours.',
				],
			],
		},
		shields: {
			title: 'Light and mid shield',
			intro: [
				'These two functions press R only part of the way, for a shield between nothing and full. You put them on a button on the Button Layout page.',
			],
			items: [
				[
					'The number',
					'How far R is pressed: 0 is not at all, and a full L or R press sends 140. On a GameCube with “Send how far L and R are pressed” off, a full press sends 255.',
				],
				[
					'Works on',
					'GameCube, PC, PlayStation, Xbox, and the GameCube Controller type on a Switch 2.',
				],
				[
					'Does nothing on',
					'A Switch, and a Switch 2 as any other controller. Their triggers are only on or off. The older Switch mode and Generic HID do nothing with it either.',
				],
				[
					'Send how far L and R are pressed',
					'Must be on for these two to work. Turn it off for a game that has trouble with half presses.',
				],
				[
					'Stick angles',
					'Holding one also counts as “+ shield” on the Stick Values page, except in Brawl / Project M.',
				],
			],
		},
		socd: {
			title: 'What each choice does',
			intro: [
				'A stick cannot point left and right at the same time, but two buttons can be held together. Each choice is explained for holding left first, and then right too.',
			],
			items: [
				['Neutral', 'Neither: the stick goes to the center.'],
				['Last one wins', 'Right, because you pressed it last.'],
				['First one wins', 'Left, because you pressed it first.'],
				[
					'Send both',
					'Both, and the game decides. Only the D-pad can do this.',
				],
				['Up wins', 'Only for up and down: up, whichever you pressed first.'],
			],
			notes: [
				'If you let go of one of the two, the other one counts again in every choice.',
			],
		},
		tournament: {
			title: 'What the Tournament rules mean',
			intro: [
				'With Tournament on, the Glyph plays by the rules of the firmware Genesis allows, on every console. You keep your button layout, colors and Wavedash choice.',
			],
			items: [
				[
					'One button for each output',
					'Two buttons may not do the same, such as two A buttons.',
				],
				[
					'Opposite directions',
					'On the sticks, left and right together give the center, as do up and down. The D-pad sends both.',
				],
				[
					'Stick values and shields',
					'Fixed. Your own are kept, and come back when you turn Tournament off.',
				],
				[
					'Travel time',
					'The stick takes a few milliseconds to reach a new position, as it does with a thumb.',
				],
				[
					'Fuzzing',
					'Each new position is at random up to one step off, as no thumb hits the same one every time.',
				],
				[
					'Lockouts',
					'Very fast inputs that are easy only on buttons are changed or blocked for a moment: repeated SDI, tilts out of an empty pivot, and an up tilt right after a crouch.',
				],
				[
					'Air dodge angle',
					'With L or R held, the stick stays at least 27° away from straight sideways, up or down when it is on a diagonal.',
				],
				['Turbo and macros', 'Do nothing.'],
			],
		},
	},

	'light-shield': 'Light shield',
	'mid-shield': 'Mid shield',
	'shields-help':
		'A full L or R press sends 140, or 255 on a GameCube with the switch below off.',
	'analog-label': 'Send how far L and R are pressed',
	'analog-help':
		'Off: L and R are only on or off, and the shields above do nothing. Tournament always works as if this is on.',

	'socd-intro': 'What happens when you hold two opposite directions (SOCD).',
	axes: [
		'D-pad up + down',
		'D-pad left + right',
		'Stick up + down',
		'Stick left + right',
		'C-stick up + down',
		'C-stick left + right',
	],
	'socd-modes': [
		'Neutral',
		'Last one wins',
		'First one wins',
		'Send both',
		'Up wins',
	],

	'colors-intro':
		'Choose a color, then click the buttons that get it. Click again to take it off.',
	'color-label': 'Color',
	'color-n': 'Color {{n}}: {{hex}}',
	'color-none': 'None',
	'color-none-help':
		'No color of its own: the LED animation shows. This one cannot be changed.',
	'color-empty-help':
		'This place is empty. Give it a color first, then click the buttons.',
	'color-all': 'All buttons',
	'color-no-light': 'no light',
	'colors-help':
		'15 colors for each Profile. MB2 to MB7 have no light. Animations and brightness are on the <0>LED page</0>. All lights together stay under the power limit, so many bright ones are each dimmer.',
	'led-page-layout':
		'The Glyph sets its own lights: their places are fixed, and the color of each button is on the <0>Glyph page</0>.',

	'tournament-label': 'Tournament',
	'tournament-only-melee':
		'Only Melee has a rule set. {{game}} Profiles send your own values.',
	'tournament-first': 'Change this first: {{shared}}.',
	'tournament-rules': [
		'One button for each output',
		'Opposite directions on a stick cancel out',
		'Stick values, shields and Wavedash of the firmware Genesis allows',
		'Travel time, fuzzing and lockouts of that firmware',
		'No turbo and no macros',
	],
	'own-values-unused':
		'This Profile has values of its own. They are kept, but not used while Tournament is on.',
	'own-values-used': 'This Profile has values of its own. They are in use now.',
	'tournament-disclaimer':
		'Passing these checks does not make the Glyph officially approved. Ask the organizers.',
	'hotkey-settings-sub-header':
		'With the <strong>Fn</strong> switch on, a hotkey also needs the Fn button. Give a button that function in your <link_glyph>Profile</link_glyph>, under Button Layout. Choose <strong>None</strong> in a list to leave a button out. Next, Previous and Load Profile switch the Profiles of your Glyph, in the order of its menu. For these, choose buttons that every Profile has: both Rivals Profiles have no D-pad left and right. Hotkeys do nothing while Tournament is on, so leave such a Profile with the menu.',
	'no-board-led':
		'Not available on the Glyph. This light uses pin 25, which the Glyph needs to read its buttons.',
	'no-macro-trigger':
		'Not available on the Glyph. Give a button the function Macro 1 to 6 instead, under Button Layout.',
};
