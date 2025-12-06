import { useState, useEffect } from 'react';
import Session from './components/Session';

function App() {
  const [audioDevices, setAudioDevices] = useState<MediaDeviceInfo[]>([]);
  const [selectedDevice, setSelectedDevice] = useState<MediaDeviceInfo | null>(null);
  const [stream, setStream] = useState<MediaStream | null>(null);

  useEffect(() => {
    navigator.mediaDevices.getUserMedia({ audio: true })
      .then(stream => {
        stream.getTracks().forEach(track => track.stop());
        return navigator.mediaDevices.enumerateDevices();
      })
      .then(devices => {
        return devices.filter(device => device.kind === 'audioinput');
      })
      .then(devices => {
        setAudioDevices(devices);
        setSelectedDevice(devices[0]);
      })
      .catch(err => {
        console.error('error accessing audio devices:', err);
      });
  }, []);

  // Get stream when device changes
  useEffect(() => {
    // Cleanup previous stream
    if (stream) {
      stream.getTracks().forEach(track => track.stop());
    }
    setStream(null);

    if (!selectedDevice) return;

    let currentStream: MediaStream | null = null;

    navigator.mediaDevices.getUserMedia({
      audio: {
        deviceId: selectedDevice.deviceId,
      },
    })
      .then(newStream => {
        currentStream = newStream;
        setStream(newStream);
      })
      .catch(err => {
        console.error('error accessing selected device:', err);
      });

    // Cleanup on unmount or device change
    return () => {
      if (currentStream) {
        currentStream.getTracks().forEach(track => track.stop());
      }
    };
  }, [selectedDevice]);

  return (
    <div style={{ padding: '2rem', display: 'flex', flexDirection: 'column', alignItems: 'center' }}>
      <h1>Skuju Vilis LLM</h1>
      <select onChange={e => setSelectedDevice(audioDevices.find(device => device.deviceId === e.target.value) || null)}>
        {audioDevices.map(device => (
          <option key={device.deviceId} value={device.deviceId}>{device.label}</option>
        ))}
      </select>
      <Session style={{ margin: '1rem' }} stream={stream} size={64} disabled={audioDevices.length === 0}  padding={16}/>
    </div>
  );
}

export default App;

