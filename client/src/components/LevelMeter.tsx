import { useState, useEffect, useRef } from 'react';

interface LevelMeterProps {
  stream: MediaStream | null;
}

export default function LevelMeter({ stream }: LevelMeterProps) {
  const [volume, setVolume] = useState(0);
  const audioContextRef = useRef<AudioContext | null>(null);
  const analyserRef = useRef<AnalyserNode | null>(null);
  const animationFrameRef = useRef<number | null>(null);

  useEffect(() => {
    // Cleanup previous audio context
    if (audioContextRef.current) {
      audioContextRef.current.close();
      audioContextRef.current = null;
    }
    if (animationFrameRef.current) {
      cancelAnimationFrame(animationFrameRef.current);
      animationFrameRef.current = null;
    }
    setVolume(0);

    if (!stream) return;

    // Create audio context and analyser
    const audioContext = new AudioContext();
    const analyser = audioContext.createAnalyser();
    analyser.fftSize = 256;
    analyser.smoothingTimeConstant = 0.8;

    const source = audioContext.createMediaStreamSource(stream);
    source.connect(analyser);

    audioContextRef.current = audioContext;
    analyserRef.current = analyser;

    // Continuously read volume
    const dataArray = new Uint8Array(analyser.frequencyBinCount);
    
    const updateVolume = () => {
      if (!analyserRef.current) return;

      analyserRef.current.getByteFrequencyData(dataArray);
      
      // Calculate average volume
      const average = dataArray.reduce((sum, value) => sum + value, 0) / dataArray.length;
      const normalizedVolume = average / 255; // Normalize to 0-1
      
      setVolume(normalizedVolume);
      animationFrameRef.current = requestAnimationFrame(updateVolume);
    };

    updateVolume();

    // Cleanup on unmount or stream change
    return () => {
      if (audioContextRef.current) {
        audioContextRef.current.close();
        audioContextRef.current = null;
      }
      if (animationFrameRef.current) {
        cancelAnimationFrame(animationFrameRef.current);
        animationFrameRef.current = null;
      }
    };
  }, [stream]);

  if (!stream) return null;

  return (
    <div style={{ marginTop: '1rem', marginBottom: '1rem' }}>
      <div style={{ 
        width: '300px', 
        height: '20px', 
        backgroundColor: '#e0e0e0', 
        borderRadius: '10px', 
        margin: '0 auto',
        overflow: 'hidden'
      }}>
        <div style={{
          width: `${volume * 100}%`,
          height: '100%',
          backgroundColor: volume > 0.7 ? '#f44336' : volume > 0.4 ? '#ff9800' : '#4caf50',
          transition: 'width 0.1s ease-out, background-color 0.1s ease-out'
        }} />
      </div>
      <div style={{ marginTop: '0.5rem', fontSize: '0.9rem', color: '#666' }}>
        Volume: {Math.round(volume * 100)}%
      </div>
    </div>
  );
}