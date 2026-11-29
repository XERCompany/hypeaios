# HypeAI OS UI Redesign — shadcn-registry design language, strictly ui/widgets

Research basis: sampled the shadcn-ui registry directory (613 registries,
github.com/shadcn-ui/ui blob/main/apps/v4/registry/directory.json) — canonical
shadcn/ui v4 (new-york), magicui, reui, kibo-ui, aceternity, basecn, cult-ui,
radix-shadcn. Shared design language extracted:

## Design language (target)

- Radius scale: 10px base (0.625rem) — cards rounded-xl, controls rounded-md,
  badges rounded-full. Already matches Theme radius tokens.
- Surfaces: flat near-black bg, cards +4-6% lighter, hairline 1px borders
  (white at 6-10%), zero gradient chrome inside apps. Elevation = border +
  subtle shadow, never gloss.
- Type: one sans family, sizes 11/13/15/24/64, medium weight controls,
  muted foreground for secondary text. Monospace only in code/terminal.
- Controls anatomy (shadcn v4): button h-9 px-4 text-sm font-medium rounded-md;
  input h-9 px-3 border hairline bg-transparent focus ring 2px;
  card padding 24px; spacing scale 4/8/12/16/24.
- Accent: single accent, near-white primary buttons on dark (inverted
  emphasis), destructive red only for destructive actions.
- Motion: 150-200ms ease-out fades/slides, no bouncy springs for chrome.

## Rules

1. ALL application/shell UI renders strictly through ui/widgets —
   no ad-hoc fill_rect/draw_text painting in apps or shell chrome.
   Canvas primitives stay inside widget implementations only.
2. Layout through Flex/Box/Panel containers, never hand-computed x/y.
3. Theme tokens only — zero hardcoded colors outside theme.cc.

## Migration waves

### Wave 1 — Foundation fixes + window chrome
- [ ] FIX: greeter sign-in card invisible (tree paints nothing on
      interactive boot — clock/branding visible, widgets missing)
- [ ] winman titlebar: Buttons (min/max/close as icon-buttons), title as
      Label, window body as Panel; drop hand-drawn chrome
- [ ] deskbar: Start button/task buttons/tray as widgets

### Wave 2 — Desktop + core apps
- [ ] deskicons: icon grid as Item/Label widgets
- [ ] hxshell: terminal surface via ScrollArea + monospace text widget
- [ ] HxEdit: TextInput-multiline (new widget) + menubar widget
- [ ] HxFiles: Table/Listbox + breadcrumb; HxView: toolbar widgets

### Wave 3 — Login/lock/settings
- [ ] flowlogin rebuilt: user list as selectable Item cards, password
      TextInput masked, PIN InputOTP, power Menu — all widgets, fixing
      the invisible-card bug by construction
- [ ] lockscr same design; registration form widgets (already close)
- [ ] SpeedStart/RevDBG/AudioPlayer/ShellEnginePanel dialogs

### Wave 4 — polish
- [ ] focus rings everywhere, keyboard navigation model, animations
- [ ] toast/menubar/contextmenu visual pass per design language
