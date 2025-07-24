import { useState, useEffect } from 'react';
import { Card, CardContent, CardHeader, CardTitle } from './components/ui/card';
import { Progress } from './components/ui/progress';
import { Badge } from './components/ui/badge';
import { CarVisualization } from './components/CarVisualization';
import { 
  Thermometer, 
  Gauge, 
  Fuel, 
  MapPin, 
  Clock, 
  Trophy,
  CloudRain,
  Sun,
  Cloud
} from 'lucide-react';

// Componente para medidor circular RPM
function CircularGauge({ value, max, label, color = "text-blue-400" }: {
  value: number;
  max: number;
  label: string;
  color?: string;
}) {
  const percentage = (value / max) * 100;
  const strokeDasharray = 2 * Math.PI * 45;
  const strokeDashoffset = strokeDasharray - (strokeDasharray * percentage) / 100;

  return (
    <div className="relative w-32 h-32 flex items-center justify-center">
      <svg className="w-32 h-32 transform -rotate-90" viewBox="0 0 100 100">
        <circle
          cx="50"
          cy="50"
          r="45"
          stroke="#374151"
          strokeWidth="4"
          fill="none"
        />
        <circle
          cx="50"
          cy="50"
          r="45"
          stroke="currentColor"
          strokeWidth="4"
          fill="none"
          strokeDasharray={strokeDasharray}
          strokeDashoffset={strokeDashoffset}
          className={`transition-all duration-300 ${color}`}
          strokeLinecap="round"
        />
      </svg>
      <div className="absolute text-center">
        <div className={`text-2xl font-bold ${color}`}>{value.toLocaleString()}</div>
        <div className="text-xs text-gray-400">{label}</div>
      </div>
    </div>
  );
}

// Componente para dados de pneu/freio
function TireData({ position, temperature, pressure, wear, brakeTemp }: {
  position: string;
  temperature: number;
  pressure: number;
  wear: number;
  brakeTemp: number;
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
    <Card className="bg-gray-900/50 border-gray-700">
      <CardHeader className="pb-2">
        <CardTitle className="text-sm text-gray-300">{position}</CardTitle>
      </CardHeader>
      <CardContent className="space-y-2">
        <div className="flex justify-between items-center">
          <span className="text-xs text-gray-400">Temp</span>
          <span className={`text-sm font-medium ${getTempColor(temperature)}`}>
            {temperature}°C
          </span>
        </div>
        <div className="flex justify-between items-center">
          <span className="text-xs text-gray-400">Pressão</span>
          <span className="text-sm">{pressure} PSI</span>
        </div>
        <div className="space-y-1">
          <div className="flex justify-between items-center">
            <span className="text-xs text-gray-400">Vida útil</span>
            <span className={`text-sm font-medium ${getWearColor(wear)}`}>
              {wear}%
            </span>
          </div>
          <Progress value={wear} className="h-2" />
        </div>
        <div className="flex justify-between items-center">
          <span className="text-xs text-gray-400">Freio</span>
          <span className={`text-sm font-medium ${getTempColor(brakeTemp)}`}>
            {brakeTemp}°C
          </span>
        </div>
      </CardContent>
    </Card>
  );
}

// Componente para card de dados do carro
function CarDataCard({ icon: Icon, title, value, unit, color = "text-white" }: {
  icon: any;
  title: string;
  value: string | number;
  unit: string;
  color?: string;
}) {
  return (
    <Card className="bg-gray-900/50 border-gray-700">
      <CardContent className="p-4">
        <div className="flex items-center space-x-3">
          <Icon className={`w-6 h-6 ${color}`} />
          <div>
            <p className="text-xs text-gray-400">{title}</p>
            <p className={`text-lg font-bold ${color}`}>
              {value} <span className="text-sm text-gray-400">{unit}</span>
            </p>
          </div>
        </div>
      </CardContent>
    </Card>
  );
}

export default function App() {
  const [currentTime, setCurrentTime] = useState(new Date());

  useEffect(() => {
    const timer = setInterval(() => setCurrentTime(new Date()), 1000);
    return () => clearInterval(timer);
  }, []);

  // Dados mock
  const driverData = {
    name: "Lewis Hamilton",
    number: 44,
    team: "Mercedes-AMG Petronas",
    photo: "https://images.unsplash.com/photo-1558618047-3c8c76ca7d13?w=200&h=200&fit=crop&crop=face"
  };

  const carData = {
    engineTemp: 105,
    waterPressure: 2.3,
    coolantTemp: 95,
    fuelLevel: 75,
    rpm: 16000,
    boost: 14
  };

  const tireData = [
    { position: "FL", temperature: 105, pressure: 23, wear: 85, brakeTemp: 780 },
    { position: "FR", temperature: 95, pressure: 22, wear: 82, brakeTemp: 650 },
    { position: "RL", temperature: 97, pressure: 21, wear: 78, brakeTemp: 790 },
    { position: "RR", temperature: 100, pressure: 21, wear: 75, brakeTemp: 850 }
  ];

  const raceData = {
    position: 1,
    currentLap: 16,
    totalLaps: 67,
    currentLapTime: "1:21.52",
    delta: -1.075,
    bestLap: "1:23.05",
    topSpeed: 287
  };

  return (
    <div className="min-h-screen bg-gray-950 text-white p-4 dark">
      <div className="max-w-7xl mx-auto space-y-6">
        
        {/* Header com informações do piloto */}
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          {/* Piloto */}
          <Card className="lg:col-span-1 bg-gray-900/50 border-gray-700">
            <CardContent className="p-6">
              <div className="flex items-center space-x-4">
                <img 
                  src={driverData.photo} 
                  alt={driverData.name}
                  className="w-16 h-16 rounded-full object-cover"
                />
                <div>
                  <h2 className="text-xl font-bold">{driverData.name}</h2>
                  <p className="text-gray-400">{driverData.team}</p>
                  <Badge variant="secondary" className="mt-1">
                    #{driverData.number}
                  </Badge>
                </div>
              </div>
            </CardContent>
          </Card>

          {/* Status da Corrida */}
          <Card className="lg:col-span-1 bg-gray-900/50 border-gray-700">
            <CardHeader>
              <CardTitle className="flex items-center space-x-2">
                <Trophy className="w-5 h-5 text-yellow-400" />
                <span>Status da Corrida</span>
              </CardTitle>
            </CardHeader>
            <CardContent className="space-y-3">
              <div className="flex justify-between">
                <span className="text-gray-400">Posição</span>
                <Badge className="bg-purple-600 text-white px-3 py-1">P{raceData.position}</Badge>
              </div>
              <div className="flex justify-between">
                <span className="text-gray-400">Volta</span>
                <span>{raceData.currentLap} / {raceData.totalLaps}</span>
              </div>
              <div className="flex justify-between">
                <span className="text-gray-400">Tempo Atual</span>
                <span className="font-mono">{raceData.currentLapTime}</span>
              </div>
              <div className="flex justify-between">
                <span className="text-gray-400">Delta</span>
                <span className={`font-mono ${raceData.delta < 0 ? 'text-green-400' : 'text-red-400'}`}>
                  {raceData.delta > 0 ? '+' : ''}{raceData.delta}s
                </span>
              </div>
            </CardContent>
          </Card>

          {/* Clima */}
          <Card className="lg:col-span-1 bg-gray-900/50 border-gray-700">
            <CardHeader>
              <CardTitle className="flex items-center space-x-2">
                <Sun className="w-5 h-5 text-yellow-400" />
                <span>Melbourne Grand Prix Circuit</span>
              </CardTitle>
            </CardHeader>
            <CardContent>
              <div className="flex items-center justify-between">
                <div>
                  <p className="text-3xl font-bold">75°F</p>
                  <p className="text-gray-400">Ensolarado</p>
                </div>
                <Sun className="w-12 h-12 text-yellow-400" />
              </div>
              <div className="mt-4 grid grid-cols-3 gap-2 text-xs">
                <div className="text-center">
                  <Cloud className="w-4 h-4 mx-auto mb-1 text-gray-400" />
                  <p>11am</p>
                  <p>72° 20%</p>
                </div>
                <div className="text-center">
                  <CloudRain className="w-4 h-4 mx-auto mb-1 text-blue-400" />
                  <p>12pm</p>
                  <p>70° 65%</p>
                </div>
                <div className="text-center">
                  <CloudRain className="w-4 h-4 mx-auto mb-1 text-blue-400" />
                  <p>1pm</p>
                  <p>68° 90%</p>
                </div>
              </div>
            </CardContent>
          </Card>
        </div>

        {/* Dados do carro e RPM */}
        <div className="grid grid-cols-1 lg:grid-cols-4 gap-6">
          <div className="lg:col-span-3 grid grid-cols-2 md:grid-cols-4 gap-4">
            <CarDataCard 
              icon={Thermometer}
              title="Motor"
              value={carData.engineTemp}
              unit="°C"
              color="text-orange-400"
            />
            <CarDataCard 
              icon={Gauge}
              title="Pressão H2O"
              value={carData.waterPressure}
              unit="bar"
              color="text-blue-400"
            />
            <CarDataCard 
              icon={Thermometer}
              title="Arrefecimento"
              value={carData.coolantTemp}
              unit="°C"
              color="text-green-400"
            />
            <CarDataCard 
              icon={Fuel}
              title="Combustível"
              value={carData.fuelLevel}
              unit="%"
              color="text-yellow-400"
            />
          </div>
          
          <div className="flex justify-center">
            <CircularGauge 
              value={carData.rpm}
              max={20000}
              label="RPM"
              color="text-red-400"
            />
          </div>
        </div>

        {/* Visualização do Carro 2D com Pneus e Freios */}
        <Card className="bg-gray-900/50 border-gray-700">
          <CardHeader>
            <CardTitle className="flex items-center space-x-2">
              <div className="w-5 h-5 bg-blue-500 rounded-full"></div>
              <span>Telemetria do Veículo - Mercedes-AMG F1</span>
            </CardTitle>
          </CardHeader>
          <CardContent className="p-6">
            <CarVisualization tireData={tireData} />
          </CardContent>
        </Card>

        {/* Dados detalhados dos pneus (versão tradicional como backup) */}
        <Card className="bg-gray-900/50 border-gray-700 lg:hidden">
          <CardHeader>
            <CardTitle>Dados Detalhados dos Pneus</CardTitle>
          </CardHeader>
          <CardContent>
            <div className="grid grid-cols-2 gap-4">
              {tireData.map((tire) => (
                <TireData key={tire.position} {...tire} />
              ))}
            </div>
          </CardContent>
        </Card>

        {/* Mapa do Circuito (Simplificado) */}
        <Card className="bg-gray-900/50 border-gray-700">
          <CardHeader>
            <CardTitle className="flex items-center space-x-2">
              <MapPin className="w-5 h-5 text-green-400" />
              <span>Circuit Map - Melbourne Grand Prix</span>
            </CardTitle>
          </CardHeader>
          <CardContent>
            <div className="relative bg-gray-800 rounded-lg p-8 h-64 overflow-hidden">
              {/* Simulação simples do circuito */}
              <svg viewBox="0 0 400 200" className="w-full h-full">
                <path
                  d="M 50 100 Q 50 50, 100 50 L 300 50 Q 350 50, 350 100 L 350 150 Q 350 150, 300 150 L 100 150 Q 50 150, 50 100"
                  fill="none"
                  stroke="#374151"
                  strokeWidth="20"
                  strokeLinecap="round"
                />
                <path
                  d="M 50 100 Q 50 50, 100 50 L 300 50 Q 350 50, 350 100 L 350 150 Q 350 150, 300 150 L 100 150 Q 50 150, 50 100"
                  fill="none"
                  stroke="#10B981"
                  strokeWidth="3"
                  strokeLinecap="round"
                  strokeDasharray="5,5"
                />
                {/* Posição do carro */}
                <circle cx="120" cy="50" r="6" fill="#EF4444" />
                <text x="130" y="45" fill="#EF4444" fontSize="12" fontWeight="bold">
                  #{driverData.number}
                </text>
              </svg>
              
              <div className="absolute bottom-4 right-4 space-y-2">
                <div className="flex items-center space-x-2 text-sm">
                  <div className="w-3 h-3 bg-red-500 rounded-full"></div>
                  <span>Posição Atual</span>
                </div>
                <div className="flex items-center space-x-2 text-sm">
                  <div className="w-3 h-1 bg-green-500"></div>
                  <span>Linha da Pista</span>
                </div>
              </div>
            </div>
          </CardContent>
        </Card>

        {/* Estatísticas da Corrida */}
        <div className="grid grid-cols-1 md:grid-cols-3 gap-6">
          <Card className="bg-gray-900/50 border-gray-700">
            <CardHeader>
              <CardTitle className="text-center">Melhor Volta</CardTitle>
            </CardHeader>
            <CardContent className="text-center">
              <p className="text-3xl font-bold text-green-400 font-mono">
                {raceData.bestLap}
              </p>
            </CardContent>
          </Card>
          
          <Card className="bg-gray-900/50 border-gray-700">
            <CardHeader>
              <CardTitle className="text-center">Velocidade Máxima</CardTitle>
            </CardHeader>
            <CardContent className="text-center">
              <p className="text-3xl font-bold text-blue-400">
                {raceData.topSpeed} <span className="text-lg text-gray-400">km/h</span>
              </p>
            </CardContent>
          </Card>
          
          <Card className="bg-gray-900/50 border-gray-700">
            <CardHeader>
              <CardTitle className="text-center">Boost</CardTitle>
            </CardHeader>
            <CardContent className="text-center">
              <p className="text-3xl font-bold text-yellow-400">
                {carData.boost} <span className="text-lg text-gray-400">PSI</span>
              </p>
            </CardContent>
          </Card>
        </div>
      </div>
    </div>
  );
}