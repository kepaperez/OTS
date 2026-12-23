import { useEffect, useRef, useState } from "react";
import { createRoot } from "react-dom/client";
// @ts-ignore (the JUCE bridge ships without types)
import * as Juce from "juce-framework-frontend";
import "./style.css";

const drive = Juce.getSliderState("drive");
const clamp = (v: number) => Math.min(1, Math.max(0, v));

const typeState = Juce.getComboBoxState("type");
const bypassState = Juce.getToggleState("bypass");

function TypePicker() {
  const [index, setIndex] = useState<number>(typeState.getChoiceIndex());

  useEffect(() => {
    const update = () => setIndex(typeState.getChoiceIndex());
    const a = typeState.valueChangedEvent.addListener(update);
    const b = typeState.propertiesChangedEvent.addListener(update);
    update();
    return () => {
      typeState.valueChangedEvent.removeListener(a);
      typeState.propertiesChangedEvent.removeListener(b);
    };
  }, []);

  return (
    <>
      <div className="lcd" aria-live="polite">
        <span>Type</span>
        <span>{["Clean", "Crunchy", "Distorted"][index]}</span>
      </div>
      <div className="types">
        {["Clean", "Crunchy", "Distorted"].map((name, i) => (
          <button key={name} aria-pressed={index === i}
            onClick={() => { typeState.setChoiceIndex(i); setIndex(i); }}>
            {name}
          </button>
        ))}
      </div>
    </>
  );
}

function Level({ id, label }: { id: string; label: string }) {
  const [state] = useState(() => Juce.getSliderState(id));
  const [value, setValue] = useState<number>(state.getNormalisedValue());
  const last = useRef(0);

  useEffect(() => {
    const listener = state.valueChangedEvent.addListener(() => setValue(state.getNormalisedValue()));
    setValue(state.getNormalisedValue());
    return () => state.valueChangedEvent.removeListener(listener);
  }, [state]);

  const set = (v: number) => { state.setNormalisedValue(clamp(v)); setValue(clamp(v)); };
  const db = value * 48 - 24;

  return (
    <div className="level">
      <span>{label}</span>
      <div
        className="dial" role="slider" tabIndex={0} aria-label={label}
        aria-valuemin={-24} aria-valuemax={24} aria-valuenow={Math.round(db)}
        style={{ transform: `rotate(${value * 270 - 135}deg)` }}
        onPointerDown={(e) => {
          e.currentTarget.setPointerCapture(e.pointerId);
          last.current = e.clientY;
          state.sliderDragStarted();
        }}
        onPointerMove={(e) => {
          if (!e.currentTarget.hasPointerCapture(e.pointerId)) return;
          set(state.getNormalisedValue() + (last.current - e.clientY) / (e.shiftKey ? 1000 : 200));
          last.current = e.clientY;
        }}
        onLostPointerCapture={() => state.sliderDragEnded()}
        onDoubleClick={() => set(0.5)}
        onKeyDown={(e) => {
          const step = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key];
          if (step) { e.preventDefault(); set(value + step / 96); }
        }}
      />
      <span>{db.toFixed(1)} dB</span>
    </div>
  );
}

function App() {
  const [value, setValue] = useState<number>(drive.getNormalisedValue());
  const last = useRef(0);

  useEffect(() => {
    const id = drive.valueChangedEvent.addListener(() => setValue(drive.getNormalisedValue()));
    return () => drive.valueChangedEvent.removeListener(id);
  }, []);

  const set = (v: number) => {
    drive.setNormalisedValue(clamp(v));
    setValue(clamp(v));
  };
  const [bypassed, setBypassed] = useState<boolean>(bypassState.getValue());

  useEffect(() => {
    const update = () => setBypassed(bypassState.getValue());
    const listener = bypassState.valueChangedEvent.addListener(update);
    update();
    return () => bypassState.valueChangedEvent.removeListener(listener);
  }, []);

  return (
    <main style={{ "--heat": value } as React.CSSProperties}>
      <header>
        <div className="brand">
          <h1>ots saturation</h1>
          <button aria-pressed={bypassed} onClick={() => {
            const next = !bypassed;
            bypassState.setValue(next);
            setBypassed(next);
          }}>Bypass</button>
        </div>
        <div className="levels">
          <Level id="input" label="Input" />
          <Level id="output" label="Output" />
        </div>
      </header>
      <div className="drive-ctl">
        <div
          className="knob" role="slider" tabIndex={0} aria-label="Drive"
          aria-valuemin={0} aria-valuemax={100} aria-valuenow={Math.round(value * 100)}
          onPointerDown={(e) => {
            e.currentTarget.setPointerCapture(e.pointerId);
            last.current = e.clientY;
            drive.sliderDragStarted();
          }}
          onPointerMove={(e) => {
            if (!e.currentTarget.hasPointerCapture(e.pointerId)) return;
            set(drive.getNormalisedValue() + (last.current - e.clientY) / (e.shiftKey ? 1000 : 200));
            last.current = e.clientY;
          }}
          onLostPointerCapture={() => drive.sliderDragEnded()}
          onDoubleClick={() => set(0.25)}
          onKeyDown={(e) => {
            const step = { ArrowUp: 0.01, ArrowRight: 0.01, ArrowDown: -0.01, ArrowLeft: -0.01 }[e.key];
            if (step) { e.preventDefault(); set(value + step); }
          }}
        >
          <div className="cap" style={{ transform: `rotate(${value * 270 - 135}deg)` }} />
        </div>
        <output>{Math.round(value * 100)}%</output>
      </div>
      <TypePicker />
    </main>
  );
}
createRoot(document.getElementById("root")!).render(<App />);