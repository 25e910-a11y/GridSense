import { useState } from 'react';
import type { FC } from 'react';
import { Play, X, Zap, AlertTriangle, ShieldCheck, Cpu, Flame, BarChart2, AlertCircle, CheckCircle } from 'lucide-react';

interface SimulateModalProps {
  isOpen: boolean;
  onClose: () => void;
  deviceId: number;
  onInject: (scenario: {
    name: string;
    phase: string;
    voltage: number;
    current: number;
    power: number;
    energy: number;
    power_factor: number;
    frequency: number;
    temperature: number;
    data_quality: string;
  }) => Promise<void>;
}

export const SimulateModal: FC<SimulateModalProps> = ({
  isOpen,
  onClose,
  deviceId,
  onInject,
}) => {
  const [injecting, setInjecting] = useState<string | null>(null);
  const [errorMessage, setErrorMessage] = useState<string | null>(null);
  const [successMessage, setSuccessMessage] = useState<string | null>(null);

  if (!isOpen) return null;

  const scenarios = [
    {
      id: 'nominal',
      name: '1. Normal',
      desc: 'All three phases normal: 230 V, 4.2 A, 50 Hz, PF 0.98, 34 °C. No fault should show.',
      icon: <ShieldCheck size={20} style={{ color: '#10b981' }} />,
      color: '#10b981',
      payload: {
        name: 'Nominal 3-Phase',
        phase: 'R',
        voltage: 230.2,
        current: 4.2,
        power: 946.0,
        energy: 145.2,
        power_factor: 0.98,
        frequency: 50.02,
        temperature: 34.5,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'overvoltage',
      name: '2. Overvoltage on phase R',
      desc: 'Phase R goes to 258.5 V. The limit is 253 V (110% of 230 V).',
      icon: <Zap size={20} style={{ color: '#ef4444' }} />,
      color: '#ef4444',
      payload: {
        name: 'Overvoltage',
        phase: 'R',
        voltage: 258.5,
        current: 4.6,
        power: 1160.0,
        energy: 146.0,
        power_factor: 0.97,
        frequency: 50.03,
        temperature: 36.2,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'undervoltage',
      name: '3. Undervoltage on phase B',
      desc: 'Phase B drops to 184 V. The limit is 195.5 V (85% of 230 V).',
      icon: <AlertTriangle size={20} style={{ color: '#f59e0b' }} />,
      color: '#f59e0b',
      payload: {
        name: 'Undervoltage',
        phase: 'B',
        voltage: 184.0,
        current: 3.8,
        power: 680.0,
        energy: 140.5,
        power_factor: 0.96,
        frequency: 49.85,
        temperature: 35.0,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'overcurrent',
      name: '4. Overcurrent on phase Y',
      desc: 'Phase Y goes to 38.4 A. This only raises a fault if OVERCURRENT_AMPS is set in backend/.env.',
      icon: <Zap size={20} style={{ color: '#f43f5e' }} />,
      color: '#f43f5e',
      payload: {
        name: 'Overcurrent',
        phase: 'Y',
        voltage: 228.0,
        current: 38.4,
        power: 8350.0,
        energy: 155.0,
        power_factor: 0.95,
        frequency: 49.95,
        temperature: 42.0,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'imbalance',
      name: '5. Current imbalance',
      desc: 'Phase Y takes 16.5 A while R and B take 4.2 A. The live page shows it. No alarm is set on current imbalance.',
      icon: <BarChart2 size={20} style={{ color: '#fbbf24' }} />,
      color: '#fbbf24',
      payload: {
        name: 'Imbalance',
        phase: 'Y',
        voltage: 229.0,
        current: 16.5,
        power: 3650.0,
        energy: 154.0,
        power_factor: 0.96,
        frequency: 50.01,
        temperature: 38.5,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'thermal',
      name: '6. High enclosure temperature',
      desc: 'The DS18B20 reads 68.5 °C. The warning limit is 65 °C.',
      icon: <Flame size={20} style={{ color: '#f97316' }} />,
      color: '#f97316',
      payload: {
        name: 'High temperature',
        phase: 'R',
        voltage: 230.0,
        current: 4.3,
        power: 970.0,
        energy: 145.5,
        power_factor: 0.98,
        frequency: 50.02,
        temperature: 68.5,
        data_quality: 'GOOD',
      },
    },
    {
      id: 'sensor_comm',
      name: '7. PZEM not answering',
      desc: 'The PZEM on phase B stops replying. This should show as a sensor error, not a lost phase.',
      icon: <Cpu size={20} style={{ color: '#a855f7' }} />,
      color: '#a855f7',
      payload: {
        name: 'Sensor error',
        phase: 'B',
        voltage: 0.0,
        current: 0.0,
        power: 0.0,
        energy: 139.8,
        power_factor: 0.0,
        frequency: 0.0,
        temperature: 34.2,
        data_quality: 'SENSOR_COMM_TIMEOUT',
      },
    },
  ];

  const handleSelect = async (sc: typeof scenarios[0]) => {
    setInjecting(sc.id);
    setErrorMessage(null);
    setSuccessMessage(null);
    try {
      await onInject(sc.payload);
      setSuccessMessage(`"${sc.name}" sent. Check the live page.`);
      setTimeout(() => {
        onClose();
        setSuccessMessage(null);
      }, 750);
    } catch (err: unknown) {
      const axiosErr = err as { response?: { status?: number; data?: { detail?: string } }; message?: string };
      if (axiosErr.response?.status === 401) {
        setErrorMessage(
          'Your login has expired. Sign in again to send test readings.'
        );
      } else if (axiosErr.response?.status === 403) {
        setErrorMessage("Your role can't send test readings.");
      } else if (axiosErr.response?.data?.detail) {
        setErrorMessage(`Test readings refused: ${axiosErr.response.data.detail}`);
      } else {
        setErrorMessage("Can't reach the backend.");
      }
    } finally {
      setInjecting(null);
    }
  };

  return (
    <div className="modal-overlay" onClick={onClose}>
      <div className="modal-content" style={{ maxWidth: 620 }} onClick={(e) => e.stopPropagation()}>
        <div className="modal-header">
          <div style={{ display: 'flex', alignItems: 'center', gap: 8 }}>
            <Play size={20} style={{ color: '#0ea5e9' }} />
            <h3 className="modal-title">Engineering Scenario &amp; Fault Simulator</h3>
          </div>
          <button type="button" className="modal-close-btn" onClick={onClose}>
            <X size={18} />
          </button>
        </div>

        <p style={{ fontSize: '0.8rem', color: 'var(--text-secondary)', marginBottom: '1rem' }}>
          Pick a case to send test readings to device #{deviceId}. They are saved and shown as demo data.
        </p>

        {/* Error Alert */}
        {errorMessage && (
          <div
            style={{
              padding: '0.85rem 1rem',
              borderRadius: 'var(--radius-md)',
              background: 'rgba(239, 68, 68, 0.15)',
              border: '1px solid rgba(239, 68, 68, 0.4)',
              marginBottom: '1rem',
              display: 'flex',
              alignItems: 'flex-start',
              gap: 10,
              color: '#fca5a5',
              fontSize: '0.82rem',
              lineHeight: 1.4,
            }}
            role="alert"
          >
            <AlertCircle size={18} style={{ flexShrink: 0, color: '#ef4444', marginTop: 1 }} />
            <span>{errorMessage}</span>
          </div>
        )}

        {/* Success Alert */}
        {successMessage && (
          <div
            style={{
              padding: '0.85rem 1rem',
              borderRadius: 'var(--radius-md)',
              background: 'rgba(16, 185, 129, 0.15)',
              border: '1px solid rgba(16, 185, 129, 0.4)',
              marginBottom: '1rem',
              display: 'flex',
              alignItems: 'center',
              gap: 10,
              color: '#6ee7b7',
              fontSize: '0.82rem',
            }}
          >
            <CheckCircle size={18} style={{ flexShrink: 0, color: '#10b981' }} />
            <span>{successMessage}</span>
          </div>
        )}

        <div style={{ display: 'flex', flexDirection: 'column', gap: '0.75rem', maxHeight: 420, overflowY: 'auto' }}>
          {scenarios.map((sc) => (
            <div
              key={sc.id}
              onClick={() => handleSelect(sc)}
              style={{
                padding: '0.85rem 1rem',
                borderRadius: 'var(--radius-md)',
                background: 'rgba(255, 255, 255, 0.03)',
                border: '1px solid var(--border-subtle)',
                display: 'flex',
                alignItems: 'center',
                gap: 12,
                cursor: 'pointer',
                transition: 'all 0.2s ease',
              }}
              onMouseEnter={(e) => {
                e.currentTarget.style.borderColor = sc.color;
                e.currentTarget.style.background = `${sc.color}10`;
              }}
              onMouseLeave={(e) => {
                e.currentTarget.style.borderColor = 'var(--border-subtle)';
                e.currentTarget.style.background = 'rgba(255, 255, 255, 0.03)';
              }}
            >
              <div style={{ flexShrink: 0 }}>{sc.icon}</div>
              <div style={{ flex: 1 }}>
                <strong style={{ color: '#fff', fontSize: '0.86rem', display: 'block', marginBottom: 2 }}>
                  {sc.name}
                </strong>
                <p style={{ fontSize: '0.74rem', color: 'var(--text-secondary)', margin: 0 }}>
                  {sc.desc}
                </p>
              </div>
              <button
                type="button"
                className="btn btn-secondary"
                style={{ fontSize: '0.72rem', padding: '0.35rem 0.75rem', whiteSpace: 'nowrap' }}
              >
                {injecting === sc.id ? 'Injecting...' : 'Inject'}
              </button>
            </div>
          ))}
        </div>
      </div>
    </div>
  );
};
