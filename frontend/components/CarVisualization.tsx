import { Card, CardContent, CardHeader, CardTitle } from './ui/card';
import { Progress } from './ui/progress';

// Componente para dados de pneu/freio compacto
function CompactTireData({ position, temperature, pressure, wear, brakeTemp, className }: {
  position: string;
  temperature: number;
  pressure: number;
  wear: number;
  brakeTemp: number;
  className?: string;
}) {
  const getTempColor = (temp: number) => {
    if (temp > 100) return "text-red-400";
    if (temp > 80) return "text-orange-400";
    return "text-green-400";
  };

  const getWearColor = (wear: number) => {
    if (wear < 30) return "text-red-400";
    if (wear < 60) return "text-orange-400";
    return "text-green-400";
  };

  return (
    <div className={`bg-gray-800/70 backdrop-blur-sm rounded-lg p-3 border border-gray-600 ${className}`}>
      <div className="text-center mb-2">
        <h4 className="text-sm font-bold text-gray-200">{position}</h4>
      </div>
      
      <div className="space-y-1 text-xs">
        <div className="flex justify-between">
          <span className="text-gray-400">Temp:</span>
          <span className={`font-medium ${getTempColor(temperature)}`}>
            {temperature}°C
          </span>
        </div>
        
        <div className="flex justify-between">
          <span className="text-gray-400">PSI:</span>
          <span className="text-white">{pressure}</span>
        </div>
        
        <div className="space-y-1">
          <div className="flex justify-between">
            <span className="text-gray-400">Vida:</span>
            <span className={`font-medium ${getWearColor(wear)}`}>
              {wear}%
            </span>
          </div>
          <Progress value={wear} className="h-1" />
        </div>
        
        <div className="flex justify-between">
          <span className="text-gray-400">Freio:</span>
          <span className={`font-medium ${getTempColor(brakeTemp)}`}>
            {brakeTemp}°C
          </span>
        </div>
      </div>
    </div>
  );
}

// Componente principal de visualização do carro
export function CarVisualization({ tireData }: {
  tireData: Array<{
    position: string;
    temperature: number;
    pressure: number;
    wear: number;
    brakeTemp: number;
  }>;
}) {
  // Organizar dados por posição
  const tires = {
    FL: tireData.find(t => t.position === "FL")!,
    FR: tireData.find(t => t.position === "FR")!,
    RL: tireData.find(t => t.position === "RL")!,
    RR: tireData.find(t => t.position === "RR")!,
  };

  return (
    <div className="relative w-full max-w-4xl mx-auto">
      {/* Container principal com o carro no centro */}
      <div className="relative bg-gray-900/30 rounded-2xl p-8 min-h-96">
        
        {/* Dados do pneu dianteiro esquerdo */}
        <div className="absolute top-4 left-4">
          <CompactTireData {...tires.FL} />
        </div>
        
        {/* Dados do pneu dianteiro direito */}
        <div className="absolute top-4 right-4">
          <CompactTireData {...tires.FR} />
        </div>
        
        {/* Dados do pneu traseiro esquerdo */}
        <div className="absolute bottom-4 left-4">
          <CompactTireData {...tires.RL} />
        </div>
        
        {/* Dados do pneu traseiro direito */}
        <div className="absolute bottom-4 right-4">
          <CompactTireData {...tires.RR} />
        </div>
        
        {/* Carro 2D no centro */}
        <div className="absolute inset-0 flex items-center justify-center">
          <svg
            viewBox="0 0 300 500"
            className="w-48 h-80 drop-shadow-2xl"
            style={{ filter: 'drop-shadow(0 0 20px rgba(59, 130, 246, 0.3))' }}
          >
            {/* Sombra do carro */}
            <g transform="translate(5, 5)" opacity="0.3">
              {/* Corpo principal - sombra */}
              <rect x="80" y="100" width="140" height="300" rx="25" fill="#000000" />
              {/* Bico - sombra */}
              <path d="M 130 100 L 170 100 L 180 60 L 150 50 L 120 60 Z" fill="#000000" />
              {/* Asa traseira - sombra */}
              <rect x="60" y="380" width="180" height="20" rx="10" fill="#000000" />
            </g>
            
            {/* Corpo principal do carro */}
            <rect x="80" y="100" width="140" height="300" rx="25" fill="url(#carGradient)" stroke="#3B82F6" strokeWidth="2" />
            
            {/* Bico frontal */}
            <path d="M 130 100 L 170 100 L 180 60 L 150 50 L 120 60 Z" fill="url(#frontGradient)" stroke="#3B82F6" strokeWidth="2" />
            
            {/* Cockpit */}
            <rect x="120" y="200" width="60" height="100" rx="15" fill="#1F2937" stroke="#374151" strokeWidth="1" />
            
            {/* Pneus dianteiros */}
            <rect x="50" y="120" width="25" height="60" rx="12" fill="#EF4444" stroke="#DC2626" strokeWidth="2" />
            <rect x="225" y="120" width="25" height="60" rx="12" fill="#EF4444" stroke="#DC2626" strokeWidth="2" />
            
            {/* Pneus traseiros */}
            <rect x="45" y="320" width="35" height="80" rx="17" fill="#EF4444" stroke="#DC2626" strokeWidth="2" />
            <rect x="220" y="320" width="35" height="80" rx="17" fill="#EF4444" stroke="#DC2626" strokeWidth="2" />
            
            {/* Asa traseira */}
            <rect x="60" y="380" width="180" height="20" rx="10" fill="url(#wingGradient)" stroke="#3B82F6" strokeWidth="2" />
            
            {/* Asa dianteira */}
            <rect x="70" y="80" width="160" height="15" rx="7" fill="url(#wingGradient)" stroke="#3B82F6" strokeWidth="2" />
            
            {/* Detalhes adicionais */}
            {/* Linhas de velocidade */}
            <g stroke="#60A5FA" strokeWidth="1" opacity="0.6">
              <line x1="100" y1="250" x2="90" y2="250" />
              <line x1="100" y1="270" x2="85" y2="270" />
              <line x1="100" y1="290" x2="90" y2="290" />
              <line x1="200" y1="250" x2="210" y2="250" />
              <line x1="200" y1="270" x2="215" y2="270" />
              <line x1="200" y1="290" x2="210" y2="290" />
            </g>
            
            {/* Número do carro */}
            <text x="150" y="180" textAnchor="middle" fill="#FFFFFF" fontSize="24" fontWeight="bold">44</text>
            
            {/* Definições de gradientes */}
            <defs>
              <linearGradient id="carGradient" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stopColor="#1E40AF" />
                <stop offset="50%" stopColor="#3B82F6" />
                <stop offset="100%" stopColor="#1D4ED8" />
              </linearGradient>
              <linearGradient id="frontGradient" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stopColor="#2563EB" />
                <stop offset="100%" stopColor="#1E40AF" />
              </linearGradient>
              <linearGradient id="wingGradient" x1="0%" y1="0%" x2="100%" y2="100%">
                <stop offset="0%" stopColor="#374151" />
                <stop offset="100%" stopColor="#1F2937" />
              </linearGradient>
            </defs>
          </svg>
        </div>
        
        {/* Indicadores de posição */}
        <div className="absolute top-1/3 left-1/2 transform -translate-x-1/2 -translate-y-1/2">
          <div className="bg-gray-800/90 px-3 py-1 rounded-full border border-blue-500">
            <span className="text-xs text-blue-400 font-medium">FRENTE</span>
          </div>
        </div>
        
        <div className="absolute bottom-8 left-1/2 transform -translate-x-1/2">
          <div className="bg-gray-800/90 px-3 py-1 rounded-full border border-orange-500">
            <span className="text-xs text-orange-400 font-medium">TRASEIRA</span>
          </div>
        </div>
      </div>
      
      {/* Legenda */}
      <div className="mt-4 flex justify-center space-x-6 text-xs">
        <div className="flex items-center space-x-2">
          <div className="w-3 h-3 bg-green-400 rounded-full"></div>
          <span className="text-gray-400">Temp. Normal</span>
        </div>
        <div className="flex items-center space-x-2">
          <div className="w-3 h-3 bg-orange-400 rounded-full"></div>
          <span className="text-gray-400">Temp. Alta</span>
        </div>
        <div className="flex items-center space-x-2">
          <div className="w-3 h-3 bg-red-400 rounded-full"></div>
          <span className="text-gray-400">Temp. Crítica</span>
        </div>
        <div className="flex items-center space-x-2">
          <div className="w-3 h-3 bg-red-500 rounded-full"></div>
          <span className="text-gray-400">Pneus</span>
        </div>
      </div>
    </div>
  );
}